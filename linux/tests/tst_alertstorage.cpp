// Porte de AlertSettingsTests.cs e AlertLogTests.cs.
#include "AlertSound.h"
#include "AlertStorage.h"
#include <QTemporaryDir>
#include <QtTest>

class AlertStorageTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
private slots:
    void initTestCase() { QVERIFY(dir.isValid()); }
    void missingFileStartsWithEverythingOn() {
        auto s = AlertSettings::load(dir.filePath("nada.json"));
        QVERIFY(s.isEnabled(PlasmaItem::Collar) && s.isEnabled(PlasmaItem::Ring));
    }
    void saveThenLoadKeepsEachSwitch() {
        AlertSettings s; s.set(PlasmaItem::Collar, false);
        QVERIFY(s.save(dir.filePath("sub/alerts.json")));
        auto l = AlertSettings::load(dir.filePath("sub/alerts.json"));
        QVERIFY(!l.isEnabled(PlasmaItem::Collar)); QVERIFY(l.isEnabled(PlasmaItem::Ring));
    }
    void theSpellSwitchRoundTripsAndDefaultsOn() {
        QVERIFY(AlertSettings::load(dir.filePath("nada.json")).executionersThrowEnabled);
        AlertSettings s; s.executionersThrowEnabled = false;
        QVERIFY(s.save(dir.filePath("spell.json")));
        auto l = AlertSettings::load(dir.filePath("spell.json"));
        QVERIFY(!l.executionersThrowEnabled); QVERIFY(l.collarEnabled && l.ringEnabled);
        // Um alerts.json antigo (sem a chave) liga o alerta.
        QFile f(dir.filePath("old.json")); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(R"({"Version":1,"CollarEnabled":false,"RingEnabled":true})"); f.close();
        auto o = AlertSettings::load(dir.filePath("old.json"));
        QVERIFY(o.executionersThrowEnabled); QVERIFY(!o.collarEnabled);
    }
    void corruptFileFallsBackToDefaults() {
        QFile f(dir.filePath("c.json")); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("{ isto nao e json"); f.close();
        auto s = AlertSettings::load(dir.filePath("c.json"));
        QVERIFY(s.collarEnabled && s.ringEnabled);
    }
    void soundFileNamesFollowTheConvention_data() {
        QTest::addColumn<int>("item"); QTest::addColumn<int>("kind"); QTest::addColumn<QString>("name");
        QTest::newRow("c-on") << 0 << 0 << "collar-on.wav"; QTest::newRow("c-warn") << 0 << 1 << "collar-warning.wav";
        QTest::newRow("c-off") << 0 << 2 << "collar-off.wav"; QTest::newRow("r-on") << 1 << 0 << "ring-on.wav";
        QTest::newRow("r-warn") << 1 << 1 << "ring-warning.wav"; QTest::newRow("r-off") << 1 << 2 << "ring-off.wav";
    }
    void soundFileNamesFollowTheConvention() {
        QFETCH(int, item); QFETCH(int, kind); QFETCH(QString, name);
        QCOMPARE(alertSoundFileName(PlasmaItem(item), AlertKind(kind)), name);
    }
    void logAppendsTimestampedLinesAndCreatesTheFolder() {
        const QString path = dir.filePath("logs/alerts.log");
        AlertLog log(path, [] { return QDateTime(QDate(2026, 10, 16), QTime(18, 30, 5, 123)); });
        log.write("primeiro"); log.write("segundo");
        QFile f(path); QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(f.readAll()), QString("2026-10-16 18:30:05.123  primeiro\n2026-10-16 18:30:05.123  segundo\n"));
    }
    void aBigOldLogIsRestartedAndAFailureNeverThrows() {
        const QString path = dir.filePath("big.log");
        { QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(QByteArray(300 * 1024, 'x')); }
        AlertLog log(path);
        log.write("novo");
        QFile f(path); QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll().count('\n'), 1);
        QVERIFY(QDir().mkpath(dir.filePath("pasta.log")));
        AlertLog(dir.filePath("pasta.log")).write("nao grava");
    }
};
QTEST_GUILESS_MAIN(AlertStorageTest)
#include "tst_alertstorage.moc"
