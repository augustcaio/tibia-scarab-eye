// Porte de ObsScriptRegistrationTests.cs: a edicao da colecao de cenas do OBS, contra uma configuracao falsa.
#include "ObsScriptRegistration.h"
#include <QTemporaryDir>
#include <QtTest>

using namespace ObsScriptRegistration;

namespace {
const QString Lua = "/usr/share/tibia-scarab-eye/obs/TibiaScarabEye.lua";
}

class ObsScriptTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString config() const { return dir.path(); }
    QString collection(const QString &name = "Sem_nome.json") const { return config() + "/basic/scenes/" + name; }
    void write(const QString &json, const QString &name = "Sem_nome.json", bool active = true) {
        QDir().mkpath(config() + "/basic/scenes");
        QFile f(collection(name)); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(json.toUtf8()); f.close();
        if (active) { QFile ini(config() + "/user.ini"); QVERIFY(ini.open(QIODevice::WriteOnly)); ini.write(("[Basic]\nSceneCollection=x\nSceneCollectionFile=" + name + "\n").toUtf8()); }
    }
    QString read(const QString &name = "Sem_nome.json") const { QFile f(collection(name)); if (!f.open(QIODevice::ReadOnly)) return {}; return QString::fromUtf8(f.readAll()); }
    QStringList scripts(const QString &name = "Sem_nome.json") const { return scriptEntries(read(name)); }
    Result run(Action action, bool obsOpen = false) { return apply(action, Lua, config(), [obsOpen] { return obsOpen; }); }

private slots:
    void init() { QDir(config()).removeRecursively(); QDir().mkpath(config()); }

    void registerAddsTheScriptToAnExistingList() {
        write("{\n  \"name\": \"c\",\n  \"modules\": {\n    \"scripts-tool\": [\n      {\"path\": \"/outro.lua\", \"settings\": {}}\n    ],\n    \"output-timer\": {\"a\": 1}\n  }\n}");
        QCOMPARE(run(Action::Register), Result::Ok);
        QCOMPARE(scripts(), (QStringList{Lua, "/outro.lua"}));
    }
    void registerAddsAListToModulesThatHasNone() {
        write("{\"name\": \"c\", \"modules\": {\"output-timer\": {\"a\": 1}}}");
        QCOMPARE(run(Action::Register), Result::Ok);
        QCOMPARE(scripts(), QStringList{Lua});
    }
    void registerAddsAnEmptyModulesAndAnEmptyList() {
        write("{\"name\": \"c\", \"modules\": {}}");
        QCOMPARE(run(Action::Register), Result::Ok);
        QCOMPARE(scripts(), QStringList{Lua});
        write("{\"name\": \"c\", \"modules\": {\"scripts-tool\": []}}");
        QCOMPARE(run(Action::Register), Result::Ok);
        QCOMPARE(scripts(), QStringList{Lua});
    }
    void registerCreatesModulesAndKeepsABackup() {
        const QString original = "{\"name\": \"c\", \"sources\": []}";
        write(original);
        QCOMPARE(run(Action::Register), Result::Ok);
        QCOMPARE(scripts(), QStringList{Lua});
        QFile bak(collection() + ".scarab-eye.bak"); QVERIFY(bak.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(bak.readAll()), original);
    }
    void registerMovesAnEntryFromAnotherFolderAndKeepsItsSettings() {
        write("{\"modules\": {\"scripts-tool\": [{\"path\": \"/home/x/repo/obs/TibiaScarabEye.lua\", \"settings\": {\"dx\": 7}}]}}");
        QCOMPARE(run(Action::Register), Result::Ok);
        QCOMPARE(scripts(), QStringList{Lua});
        QVERIFY(read().contains("\"dx\": 7"));
    }
    void registerTwiceDoesNotDuplicate() {
        write("{\"name\": \"c\"}");
        QCOMPARE(run(Action::Register), Result::Ok);
        QCOMPARE(run(Action::Register), Result::Ok);
        QCOMPARE(scripts(), QStringList{Lua});
    }
    void registerOnlyTouchesTheActiveCollection() {
        write("{\"name\": \"outra\"}", "Outra.json", false);
        write("{\"name\": \"ativa\"}");
        QCOMPARE(run(Action::Register), Result::Ok);
        QCOMPARE(scripts(), QStringList{Lua});
        QVERIFY(scripts("Outra.json").isEmpty());
    }
    void unregisterRemovesOnlyThisScript() {
        write("{\"modules\": {\"scripts-tool\": [{\"path\": \"/outro.lua\", \"settings\": {}}, {\"path\": \"" + Lua + "\", \"settings\": {\"dx\": 1}}], \"x\": {}}}");
        QCOMPARE(run(Action::Unregister), Result::Ok);
        QCOMPARE(scripts(), QStringList{"/outro.lua"});
        write("{\"modules\": {\"scripts-tool\": [{\"path\": \"" + Lua + "\", \"settings\": {}}]}}");
        QCOMPARE(run(Action::Unregister), Result::Ok);
        QVERIFY(scripts().isEmpty());
    }
    void unregisterLeavesACollectionWithoutTheScriptUntouched() {
        const QString original = "{\"modules\": {\"scripts-tool\": [{\"path\": \"/outro.lua\", \"settings\": {}}]}}";
        write(original);
        QCOMPARE(run(Action::Unregister), Result::Ok);
        QCOMPARE(read(), original);
        QVERIFY(!QFile::exists(collection() + ".scarab-eye.bak"));
    }
    void reportsWhenObsHasNoCollection() { QCOMPARE(run(Action::Register), Result::NoCollection); }
    void refusesToWriteBrokenJson() {
        const QString broken = "{\"name\": \"c\", ";
        write(broken);
        QVERIFY(run(Action::Register) == Result::Error);
        QCOMPARE(read(), broken);
    }
    void refusesWhileObsIsOpen() {
        const QString original = "{\"name\": \"c\"}";
        write(original);
        QCOMPARE(run(Action::Register, true), Result::ObsRunning);
        QCOMPARE(read(), original);
    }
    void picksTheOnlyCollectionWhenNoneIsMarkedActive() {
        write("{\"name\": \"unica\"}", "Unica.json", false);
        QCOMPARE(run(Action::Register), Result::Ok);
        QCOMPARE(scripts("Unica.json"), QStringList{Lua});
    }
    void aPathWithQuotesOrBackslashesStaysValidJson() {
        write("{\"name\": \"c\"}");
        const QString odd = "C:\\Users\\x\\obs\\Tibia \"Eye\".lua";
        QCOMPARE(apply(Action::Register, odd, config(), nullptr), Result::Ok);
        bool ok = false;
        const QStringList entries = scriptEntries(read(), &ok);
        QVERIFY(ok);
        QCOMPARE(entries, QStringList{"C:/Users/x/obs/Tibia \"Eye\".lua"});
    }
};
QTEST_APPLESS_MAIN(ObsScriptTest)
#include "tst_obsscript.moc"
