// Porte de PlasmaTimerTests.cs.
#include "PlasmaTimer.h"
#include <QtTest>

using namespace std::chrono_literals;
static Ms min(double m) { return Ms(qint64(m * 60000)); }
static Ms mss(int m, int s) { return Ms((m * 60 + s) * 1000); }
Q_DECLARE_METATYPE(PlasmaEvent)

class PlasmaTimerTest : public QObject {
    Q_OBJECT
private slots:
    void equippingStartsTheCountdownAndSignalsOnce() {
        PlasmaTimer t;
        QCOMPARE(t.update(false, min(0)), PlasmaNone);
        QCOMPARE(t.update(true, min(1)), PlasmaEquipped);
        QCOMPARE(t.update(true, min(2)), PlasmaNone);
        QCOMPARE(t.phase(), PlasmaPhase::Equipped);
        QCOMPARE(t.remaining(min(2)), min(29));
    }
    void warningAtNinetySecondsAndOnlyOnce() {
        PlasmaTimer t; t.update(true, Ms(0));
        QCOMPARE(t.update(true, mss(28, 29)), PlasmaNone);
        QCOMPARE(t.update(true, mss(28, 30)), PlasmaWarning);
        QCOMPARE(t.update(true, mss(28, 45)), PlasmaNone);
        QCOMPARE(t.remaining(mss(28, 45)), Ms(75000));
    }
    void expiringSignalsAndIgnoresTheSpriteUntilItDisappears() {
        PlasmaTimer t; t.update(true, Ms(0)); t.update(true, mss(29, 0));
        QCOMPARE(t.update(true, min(30)), PlasmaExpired);
        QCOMPARE(t.phase(), PlasmaPhase::Idle);
        QCOMPARE(t.update(true, min(30.5)), PlasmaNone);
        QCOMPARE(t.update(false, min(31)), PlasmaNone);
        QCOMPARE(t.update(true, min(40)), PlasmaEquipped);
        QCOMPARE(t.remaining(min(40)), min(30));
    }
    void takingOffEarlyPausesAndPutOnAgainResumes() {
        PlasmaTimer t; t.update(true, Ms(0)); t.update(false, min(10));
        QCOMPARE(t.phase(), PlasmaPhase::Paused);
        QCOMPARE(t.remaining(min(50)), min(20));
        QCOMPARE(t.update(true, min(50)), PlasmaEquipped);
        QCOMPARE(t.remaining(min(55)), min(15));
    }
    void swappingAfterTheWarningSpendsTheItem() {
        PlasmaTimer t; t.update(true, Ms(0));
        QCOMPARE(t.update(true, mss(28, 30)), PlasmaWarning);
        t.update(false, mss(28, 40));
        QCOMPARE(t.phase(), PlasmaPhase::Idle);
        QCOMPARE(t.update(true, min(35)), PlasmaEquipped);
        QCOMPARE(t.remaining(min(35)), min(30));
        QCOMPARE(t.update(true, min(35) + mss(28, 30)), PlasmaWarning);
    }
    void restartMakesTheEquippedItemNew() {
        PlasmaTimer t; t.update(true, Ms(0)); t.update(true, min(20));
        t.restart(min(20));
        QCOMPARE(t.phase(), PlasmaPhase::Equipped);
        QCOMPARE(t.remaining(min(20)), min(30));
        QCOMPARE(t.update(true, min(21)), PlasmaNone);
    }
    void restartOfAPausedItemForgetsIt() {
        PlasmaTimer t; t.update(true, Ms(0)); t.update(false, min(10));
        t.restart(min(11));
        QCOMPARE(t.phase(), PlasmaPhase::Idle);
        QCOMPARE(t.update(true, min(12)), PlasmaEquipped);
        QCOMPARE(t.remaining(min(12)), min(30));
    }
    void gameTimerGivesTheWarningWhateverOurClockSays() {
        PlasmaTimer t; t.update(true, Ms(0));
        QCOMPARE(t.remaining(Ms(0)), min(30));
        QCOMPARE(t.observeGame(TimerReader::parse("1m31"), min(10)), PlasmaNone);
        QCOMPARE(t.observeGame(TimerReader::parse("1m30"), min(10) + 1s), PlasmaWarning);
        QCOMPARE(t.observeGame(TimerReader::parse("1m29"), min(10) + 2s), PlasmaNone);
        QCOMPARE(t.remaining(min(10) + 2s), Ms(89000));
        QCOMPARE(t.update(true, min(10) + 3s), PlasmaNone);
    }
    void aMinuteLevelReadingStartsTheCountOnlyOnce() {
        PlasmaTimer t; t.update(true, Ms(0));
        t.observeGame(TimerReader::parse("11m"), min(1));
        auto s = std::chrono::duration<double>(t.remaining(min(1))).count();
        QVERIFY(s >= 11 * 60 && s <= 11 * 60 + 59);
        t.observeGame(TimerReader::parse("30m"), min(2));
        s = std::chrono::duration<double>(t.remaining(min(2))).count();
        QVERIFY(s >= 10 * 60 && s <= 11 * 60 + 59);
    }
    void gameTimerIgnoredWhileNotRunning() {
        PlasmaTimer t;
        QCOMPARE(t.observeGame(TimerReader::parse("1m10"), min(1)), PlasmaNone);
        QCOMPARE(t.phase(), PlasmaPhase::Idle);
    }
    void pauseStopsTheCountdown() {
        PlasmaTimer t; t.update(true, Ms(0));
        t.pause(min(5));
        QCOMPARE(t.phase(), PlasmaPhase::Paused);
        QCOMPARE(t.remaining(min(99)), min(25));
    }
};
QTEST_APPLESS_MAIN(PlasmaTimerTest)
#include "tst_plasmatimer.moc"
