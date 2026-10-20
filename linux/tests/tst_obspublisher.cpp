// A geometria que vai para o OBS (porte de ObsBridge.ReadState) e o arquivo obs-layout.json.
#include "ObsPublisher.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QtTest>

namespace {
RegionSpec area(const QString &id, double x, double y, double w, double h, int left, int top, int width, int height, int opacity = 100) {
    RegionSpec s;
    s.name = id; s.obsId = id; s.x = x; s.y = y; s.w = w; s.h = h; s.left = left; s.top = top; s.width = width; s.height = height; s.opacity = opacity;
    return s;
}
QJsonObject readPacket(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}
}

class ObsPublisherTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
private slots:
    void initTestCase() { QVERIFY(dir.isValid()); }

    void disabledInputGivesAnEmptyDisabledState() {
        ObsInput in; in.enabled = false; in.frame = QSize(1000, 500);
        in.overlays << ObsOverlay{area("a", .1, .1, .1, .1, 0, 0, 100, 50), true};
        const ObsState s = Obs::buildState(in);
        QVERIFY(!s.enabled); QVERIFY(s.regions.isEmpty()); QCOMPARE(s.width, 0);
        in.enabled = true; in.frame = QSize();
        QVERIFY(!Obs::buildState(in).enabled);
    }
    void cropIsRelativeToTheCapturedFrameAndContentFitsInsideTheBorder() {
        // Quadro 1000x500; recorte 100..400 x 50..150 (300x100); overlay em (700,200) na janela, com 300x100 de conteudo.
        ObsInput in; in.enabled = true; in.frame = QSize(1000, 500); in.windowOrigin = QPoint(0, 0);
        in.overlays << ObsOverlay{area("a", .1, .1, .3, .2, 700, 200, 300, 100, 80), true};
        const ObsState s = Obs::buildState(in);
        QVERIFY(s.enabled); QCOMPARE(s.width, 1000); QCOMPARE(s.height, 500);
        QCOMPARE(s.regions.size(), 1);
        const ObsRegion &r = s.regions[0];
        QCOMPARE(r.id, QString("a"));
        QCOMPARE(r.left, 700); QCOMPARE(r.top, 200);
        QCOMPARE(r.width, 306); QCOMPARE(r.height, 106); // o conteudo mais a borda de 3 px de cada lado
        QCOMPARE(r.opacity, 80); QVERIFY(r.visible);
        QCOMPARE(r.cropX, 0.1); QCOMPARE(r.cropY, 0.1); QCOMPARE(r.cropW, 0.3); QCOMPARE(r.cropH, 0.2);
        // o recorte (300x100 = 3:1) cabe em 300x100 sem escala: comeca na borda
        QCOMPARE(r.contentX, 3.0); QCOMPARE(r.contentY, 3.0); QCOMPARE(r.contentW, 300.0); QCOMPARE(r.contentH, 100.0);
    }
    void positionsAreRelativeToTheWindowOnTheScreen() {
        ObsInput in; in.enabled = true; in.frame = QSize(800, 600); in.windowOrigin = QPoint(120, 80);
        in.overlays << ObsOverlay{area("a", 0, 0, .5, .5, 620, 480, 200, 100), false};
        const ObsRegion r = Obs::buildState(in).regions[0];
        QCOMPARE(r.left, 500); QCOMPARE(r.top, 400); // coordenadas de tela - origem da janela
        QVERIFY(!r.visible); // escondida (editando, ou camada escondida): existe no layout mas nao aparece
    }
    void aContentLargerOrNarrowerThanTheCropIsScaledAndCentered() {
        // Recorte 200x100 numa overlay com 100x100 de conteudo: escala 0,5, centrado na vertical.
        ObsInput in; in.enabled = true; in.frame = QSize(1000, 1000);
        in.overlays << ObsOverlay{area("a", 0, 0, .2, .1, 0, 0, 100, 100), true};
        const ObsRegion r = Obs::buildState(in).regions[0];
        QCOMPARE(r.contentW, 100.0); QCOMPARE(r.contentH, 50.0);
        QCOMPARE(r.contentX, 3.0); QCOMPARE(r.contentY, 3.0 + 25.0);
    }
    void regionsKeepTheLayerOrder() {
        ObsInput in; in.enabled = true; in.frame = QSize(500, 500);
        for (const char *id : {"baixo", "meio", "cima"}) in.overlays << ObsOverlay{area(id, .1, .1, .1, .1, 0, 0, 50, 50), true};
        const ObsState s = Obs::buildState(in);
        QCOMPARE(s.regions[0].id, QString("baixo")); QCOMPARE(s.regions[2].id, QString("cima"));
    }

    void thePacketIsWrittenWithTheFieldsTheLuaScriptReads() {
        ObsPublisher pub(dir.filePath("p/obs-layout.json"));
        ObsInput in; in.enabled = true; in.frame = QSize(1000, 500);
        in.overlays << ObsOverlay{area("abcdef123456", .1, .1, .3, .2, 700, 200, 300, 100), true};
        QVERIFY(pub.publish(Obs::buildState(in), 1000));
        const QJsonObject p = readPacket(pub.path());
        QCOMPARE(p["Version"].toInt(), 1);
        QCOMPARE(p["Revision"].toInt(), 1);
        QVERIFY(!p["Session"].toString().isEmpty());
        QCOMPARE(p["Heartbeat"].toDouble(), 1000.0);
        const QJsonObject layout = p["Layout"].toObject();
        QCOMPARE(layout["Enabled"].toBool(), true);
        QCOMPARE(layout["Width"].toInt(), 1000); QCOMPARE(layout["Height"].toInt(), 500);
        const QJsonObject r = layout["Regions"].toArray()[0].toObject();
        for (const char *key : {"Id", "Visible", "Left", "Top", "Width", "Height", "Opacity", "CropX", "CropY", "CropW", "CropH", "ContentX", "ContentY", "ContentW", "ContentH"})
            QVERIFY2(r.contains(key), key);
    }
    void revisionChangesOnlyWithTheContentAndTheHeartbeatEverySecond() {
        ObsPublisher pub(dir.filePath("rev.json"));
        ObsInput in; in.enabled = true; in.frame = QSize(1000, 500);
        in.overlays << ObsOverlay{area("a", .1, .1, .3, .2, 700, 200, 300, 100), true};
        const ObsState a = Obs::buildState(in);
        QVERIFY(pub.publish(a, 100));
        QCOMPARE(pub.revision(), 1);
        QVERIFY(pub.publish(a, 100));            // nada mudou, mesmo segundo: nao grava de novo
        QCOMPARE(readPacket(pub.path())["Heartbeat"].toDouble(), 100.0);
        QVERIFY(pub.publish(a, 101));            // mesmo conteudo, outro segundo: so o heartbeat avanca
        QCOMPARE(pub.revision(), 1);
        QCOMPARE(readPacket(pub.path())["Heartbeat"].toDouble(), 101.0);
        in.overlays[0].spec.left = 710;
        QVERIFY(pub.publish(Obs::buildState(in), 101)); // o conteudo mudou
        QCOMPARE(pub.revision(), 2);
    }
    void stoppingPublishesADisabledLayout() {
        ObsPublisher pub(dir.filePath("off.json"));
        ObsInput in; in.enabled = true; in.frame = QSize(100, 100);
        in.overlays << ObsOverlay{area("a", .1, .1, .3, .2, 0, 0, 40, 30), true};
        pub.publish(Obs::buildState(in), 1);
        QVERIFY(pub.publishDisabled(2));
        QCOMPARE(readPacket(pub.path())["Layout"].toObject()["Enabled"].toBool(), true == false);
    }
    void aWriteFailureIsReportedNotThrown() {
        QVERIFY(QDir().mkpath(dir.filePath("isdir.json")));
        ObsPublisher pub(dir.filePath("isdir.json"));
        QString error;
        QVERIFY(!pub.publish(ObsState(), 1, &error));
        QVERIFY(!error.isEmpty());
    }
    void noTemporaryFilesAreLeftBehind() {
        ObsPublisher pub(dir.filePath("clean/obs-layout.json"));
        for (int i = 0; i < 5; i++) { ObsState s; s.enabled = true; s.width = 10 + i; s.height = 10; pub.publish(s, i); }
        QCOMPARE(QDir(dir.filePath("clean")).entryList(QDir::Files).size(), 1);
    }
};
QTEST_APPLESS_MAIN(ObsPublisherTest)
#include "tst_obspublisher.moc"
