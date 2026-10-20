// Porte de PresetStoreTests.cs e LayoutTests.cs.
#include "PresetStore.h"
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QtTest>

class PresetStoreTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString file(const QString &n) const { return dir.filePath(n); }
    static RegionSpec region(const QString &name, const QString &obsId = {}) {
        RegionSpec r;
        r.name = name; r.x = r.y = r.w = r.h = .1; r.width = 40; r.height = 30; r.obsId = obsId;
        if (!obsId.isEmpty()) r.obsTitle = "t " + obsId;
        return r;
    }
    static void writeText(const QString &path, const QByteArray &text) { QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(text); }

private slots:
    void initTestCase() { QVERIFY(dir.isValid()); }

    void saveAndOpen_roundTripsPresetsLayersAndLastUsed() {
        const QString path = file("presets.json");
        auto store = PresetStore::open(path);
        Preset *p = store.add("Combate", "Santizza", {region("Vida", "id-1"), region("Mana", "id-2")});
        p->regions[1].hidden = true;
        store.setLastUsed("Santizza", p->id);
        QVERIFY(store.save());

        auto reopened = PresetStore::open(path);
        QCOMPARE(reopened.presets().size(), size_t(1));
        const Preset &loaded = *reopened.presets()[0];
        QCOMPARE(loaded.name, QString("Combate"));
        QCOMPARE(loaded.character, QString("Santizza"));
        QCOMPARE(loaded.regions[0].name, QString("Vida"));
        QCOMPARE(loaded.regions[1].obsId, QString("id-2"));
        QVERIFY(loaded.regions[1].hidden);
        QCOMPARE(reopened.pick("santizza"), reopened.presets()[0].get());
    }

    void missingFileStartsEmptyAndACorruptOneIsKept() {
        const QString path = file("m.json");
        QVERIFY(PresetStore::open(path).presets().empty());
        writeText(path, "isto nao e json");
        QVERIFY(PresetStore::open(path).presets().empty());
        QVERIFY(QFile::exists(path + ".corrompido"));
    }

    void namesAreUniquePerScope() {
        auto store = PresetStore::open(file("n.json"));
        store.add("Combate", "Santizza", {});
        QCOMPARE(store.add("combate", "Santizza", {})->name, QString("combate (2)"));
        QCOMPARE(store.add("Combate", "Outro", {})->name, QString("Combate"));
        QCOMPARE(store.add("Combate", {}, {})->name, QString("Combate"));
        QCOMPARE(store.add("   ", {}, {})->name, QString("Preset"));
    }

    void pickPrefersLastUsedThenCharacterThenGlobal() {
        auto store = PresetStore::open(file("p.json"));
        Preset *global = store.add("Todos", {}, {});
        Preset *other = store.add("De outro", "Outro", {});
        Preset *mine = store.add("Meu", "Santizza", {});
        Preset *second = store.add("Meu 2", "Santizza", {});
        QCOMPARE(store.pick("Santizza"), mine);
        store.setLastUsed("Santizza", second->id);
        QCOMPARE(store.pick("Santizza"), second);
        store.setLastUsed("Santizza", other->id); // o ultimo usado nao serve para este personagem
        QCOMPARE(store.pick("Santizza"), mine);
        QCOMPARE(store.pick("Desconhecido"), global);
        QVERIFY(PresetStore::open(file("vazio.json")).pick("Santizza") == nullptr);
    }

    void removeForgetsLastUsed() {
        auto store = PresetStore::open(file("r.json"));
        Preset *p = store.add("A", "Santizza", {});
        store.setLastUsed("Santizza", p->id);
        store.remove(p);
        QVERIFY(store.presets().empty());
        QVERIFY(store.pick("Santizza") == nullptr);
    }

    void renameCanMoveBetweenCharacterAndEveryone() {
        auto store = PresetStore::open(file("rn.json"));
        store.add("Fixo", {}, {});
        Preset *p = store.add("Meu", "Santizza", {});
        store.rename(p, "Fixo", {});
        QCOMPARE(p->name, QString("Fixo (2)"));
        QVERIFY(p->isGlobal());
    }

    void exportAndImportBringBackWithNewIdentity() {
        auto source = PresetStore::open(file("a.json"));
        Preset *p = source.add("Combate", "Santizza", {region("Vida", "id-1")});
        const QString exported = file("export.json");
        QVERIFY(source.exportTo(exported, {p}));

        auto target = PresetStore::open(file("b.json"));
        target.add("Combate", "Santizza", {});
        auto n = target.importFrom(exported);
        QVERIFY(n.has_value());
        QCOMPARE(*n, 1);
        QCOMPARE(target.presets().size(), size_t(2));
        const Preset &added = *target.presets()[1];
        QCOMPARE(added.name, QString("Combate (2)"));
        QCOMPARE(added.character, QString("Santizza"));
        QVERIFY(added.id != p->id);
        QCOMPARE(added.regions[0].name, QString("Vida"));
        QVERIFY(added.regions[0].obsId != "id-1"); // posicoes do OBS nao sao compartilhadas
        QVERIFY(!PresetStore::open(file("b.json")).presets().empty()); // importar ja salva
    }

    void importAcceptsLayoutFromOlderVersions() {
        const QString old = file("Meu layout.json");
        writeText(old, R"({"Regions":[{"H":0.1,"Height":30,"Left":10,"Name":"Minimapa","ObsId":"x","ObsTitle":"t","Opacity":100,"Top":10,"W":0.1,"Width":40,"X":0.1,"Y":0.1}],"Version":1})");
        auto store = PresetStore::open(file("l.json"));
        QCOMPARE(store.importFrom(old).value_or(-1), 1);
        const Preset &p = *store.presets()[0];
        QCOMPARE(p.name, QString("Meu layout"));
        QVERIFY(p.isGlobal());
        QCOMPARE(p.regions[0].name, QString("Minimapa"));
        QVERIFY(!p.regions[0].hidden && !p.regions[0].locked);
    }

    void importRejectsInvalidFilesWithoutChangingStore() {
        auto store = PresetStore::open(file("i.json"));
        store.add("Existente", {}, {});
        writeText(file("lixo.json"), "nada a ver");
        writeText(file("ruim.json"), R"({"Version":1,"Presets":[{"Name":"X","Regions":[{"Name":"","W":0}]}]})");
        QString error;
        QVERIFY(!store.importFrom(file("lixo.json"), &error).has_value());
        QVERIFY(!error.isEmpty());
        QVERIFY(!store.importFrom(file("ruim.json"), &error).has_value());
        QCOMPARE(store.presets().size(), size_t(1));
    }

    void addRefusesToPassTheLimit() {
        auto store = PresetStore::open(file("lim.json"));
        for (int i = 0; i < PresetStore::MaxPresets; i++) QVERIFY(store.add(QString("P%1").arg(i), {}, {}));
        QString error;
        QVERIFY(store.add("A mais", {}, {}, &error) == nullptr);
        QVERIFY(!error.isEmpty());
    }

    void displayNameCitesTheOwnerOnlyWithoutTibia() {
        Preset global; global.name = "Todos";
        Preset mine; mine.name = "Meu"; mine.character = "Santizza";
        QCOMPARE(global.displayName(true), QString::fromUtf8("Todos (todos)"));
        QCOMPARE(mine.displayName(true), QString("Meu"));
        QCOMPARE(mine.displayName(false), QString("Meu (Santizza)"));
    }
    void safeFileNameReplacesInvalidCharacters() {
        QCOMPARE(PresetStore::safeFileName("a/b\\c:d*e?f\"g<h>i|j"), QString("a_b_c_d_e_f_g_h_i_j"));
        QCOMPARE(PresetStore::safeFileName("  "), QString("preset"));
        QCOMPARE(PresetStore::safeFileName("Combate PvE"), QString("Combate PvE"));
    }
    void duplicateKeepsTheScopeAndGivesNewIdentityToTheAreas() {
        auto store = PresetStore::open(file("dup.json"));
        Preset *p = store.add("Combate", "Santizza", {region("Vida", "id-1")});
        Preset *copy = store.duplicate(*p);
        QVERIFY(copy);
        QCOMPARE(copy->name, QString::fromUtf8("Combate cópia"));
        QCOMPARE(copy->character, QString("Santizza"));
        QVERIFY(copy->id != p->id);
        QVERIFY(copy->regions[0].obsId != "id-1");
        QCOMPARE(copy->regions[0].name, QString("Vida"));
        QCOMPARE(p->regions[0].obsId, QString("id-1")); // a original nao muda
    }

    // Um presets.json salvo pelo app Windows (DataContractJsonSerializer) abre sem ajuste.
    void opensAFileWrittenByTheWindowsApp() {
        writeText(file("win.json"), R"({"LastUsed":[{"Character":"Santizza","PresetId":"abc"}],"Presets":[{"Character":"Santizza","Id":"abc","Name":"Combate","Regions":[{"H":0.1,"Height":30,"Hidden":false,"Left":10,"Locked":false,"Name":"Vida","ObsId":"x","ObsTitle":"t","Opacity":90,"Top":10,"W":0.1,"Width":40,"X":0.1,"Y":0.1}]},{"Character":null,"Id":"def","Name":"Todos","Regions":[]}],"Version":1})");
        auto store = PresetStore::open(file("win.json"));
        QCOMPARE(store.presets().size(), size_t(2));
        QCOMPARE(store.pick("Santizza")->id, QString("abc"));
        QVERIFY(store.find("def")->isGlobal());
        QCOMPARE(store.find("abc")->regions[0].opacity, 90);
    }
};

QTEST_APPLESS_MAIN(PresetStoreTest)
#include "tst_presetstore.moc"
