// Porte de PlasmaMonitorTests.cs.
#include "Frames.h"
#include "PlasmaMonitor.h"
#include <QtTest>

using Played = std::pair<PlasmaItem, AlertKind>;
using namespace std::chrono_literals;

namespace {
struct FakeSound : IAlertSound {
    std::vector<Played> played;
    int combined = 0;
    void play(PlasmaItem item, AlertKind kind) override { played.push_back({item, kind}); }
    void playCombinedWarning() override { combined++; }
};

AreaFrame frameOf(const PixelBuffer &p) { return std::make_shared<const QList<PixelBuffer>>(QList<PixelBuffer>{p}); }
Ms mss(int m, int s) { return Ms((m * 60 + s) * 1000); }

struct Rig {
    FakeSound sound;
    Ms now{0};
    QStringList log;
    PixelBuffer withCollar = Frames::with(200, 150, {{PlasmaItem::Collar, QPoint(20, 20)}});
    PixelBuffer withRing = Frames::with(200, 150, {{PlasmaItem::Ring, QPoint(20, 20)}});
    PixelBuffer empty = Frames::empty();
    PlasmaMonitor monitor;

    explicit Rig(bool collar = true, bool ring = true)
        : monitor(&sound, [this] { return now; }, [](PlasmaItem i) { return Frames::templ(i); }, [this](const QString &m) { log << m; }) {
        monitor.setEnabled(PlasmaItem::Collar, collar);
        monitor.setEnabled(PlasmaItem::Ring, ring);
    }
    // Uma leitura a cada 500 ms, como o programa faz (cada chamada e um quadro novo).
    void tick(const PixelBuffer &f, int times = 1) { for (int i = 0; i < times; i++) { monitor.tick(frameOf(f)); now += 500ms; } }
    void advance(Ms t) { now += t; }
};
bool contains(const std::vector<Played> &v, Played p) { return std::find(v.begin(), v.end(), p) != v.end(); }
}

class PlasmaMonitorTest : public QObject {
    Q_OBJECT
private slots:
    void equippedSoundAfterTwoConsecutiveReadingsAndOnlyOnce() {
        Rig r;
        r.tick(r.withRing);
        QVERIFY(r.sound.played.empty());
        r.tick(r.withRing, 5);
        QCOMPARE(r.sound.played, (std::vector<Played>{{PlasmaItem::Ring, AlertKind::Equipped}}));
        QCOMPARE(r.monitor.read(PlasmaItem::Ring).phase, PlasmaPhase::Equipped);
        QCOMPARE(r.monitor.read(PlasmaItem::Collar).phase, PlasmaPhase::Idle);
    }
    void theSameFrameReadTwiceIsOneObservation() {
        Rig r;
        auto frame = frameOf(r.withRing);
        for (int i = 0; i < 10; i++) r.monitor.tick(frame);
        QVERIFY(r.sound.played.empty());
        r.monitor.tick(frameOf(r.withRing));
        QCOMPARE(r.sound.played, (std::vector<Played>{{PlasmaItem::Ring, AlertKind::Equipped}}));
    }
    void aSingleBadFrameDoesNotEquipOrUnequip() {
        Rig r;
        r.tick(r.withCollar); r.tick(r.empty); r.tick(r.withCollar);
        QVERIFY(r.sound.played.empty());
        r.tick(r.withCollar, 2);
        QCOMPARE(r.sound.played.size(), size_t(1));
        r.tick(r.empty, 2); r.tick(r.withCollar);
        QVERIFY(r.monitor.read(PlasmaItem::Collar).present);
        QCOMPARE(r.sound.played.size(), size_t(1));
    }
    void warningNinetySecondsBeforeTheEnd() {
        Rig r;
        r.tick(r.withCollar, 2); r.sound.played.clear();
        r.advance(mss(28, 0)); r.tick(r.withCollar);
        QVERIFY(r.sound.played.empty());
        r.advance(mss(0, 30)); r.tick(r.withCollar);
        QCOMPARE(r.sound.played, (std::vector<Played>{{PlasmaItem::Collar, AlertKind::Warning}}));
        r.tick(r.withCollar, 4);
        QCOMPARE(r.sound.played.size(), size_t(1));
    }
    void withoutAFrameTheCountdownKeepsRunning() {
        Rig r;
        r.tick(r.withRing, 2); r.sound.played.clear();
        r.advance(mss(28, 30));
        r.monitor.tick(nullptr);
        QCOMPARE(r.monitor.source(), PlasmaSource::NoObs);
        QCOMPARE(r.sound.played, (std::vector<Played>{{PlasmaItem::Ring, AlertKind::Warning}}));
    }
    void removingNeedsSeveralReadingsThenPauses() {
        Rig r;
        r.tick(r.withRing, 2); r.advance(mss(10, 0));
        r.tick(r.empty, PlasmaMonitor::MissesToRemove - 1);
        QCOMPARE(r.monitor.read(PlasmaItem::Ring).phase, PlasmaPhase::Equipped);
        r.tick(r.empty);
        auto reading = r.monitor.read(PlasmaItem::Ring);
        QCOMPARE(reading.phase, PlasmaPhase::Paused);
        const double min = std::chrono::duration<double>(reading.remaining).count() / 60;
        QVERIFY(min >= 19 && min <= 20);
    }
    void removedSoundWhenTheSpriteLeavesTheSlot() {
        Rig r;
        r.tick(r.withCollar, 2); r.sound.played.clear();
        r.tick(r.empty, PlasmaMonitor::MissesToRemove - 1);
        QVERIFY(r.sound.played.empty());
        r.tick(r.empty, 3);
        QCOMPARE(r.sound.played, (std::vector<Played>{{PlasmaItem::Collar, AlertKind::Removed}}));
    }
    void noRemovedSoundWhenTheGameGoesAway() {
        Rig r;
        r.tick(r.empty, 6);
        QVERIFY(r.sound.played.empty());
        r.tick(r.withRing, 2); r.sound.played.clear();
        r.monitor.pause();
        QVERIFY(r.sound.played.empty());
    }
    void bothWarningTogetherPlayTheCombinedSoundOnce() {
        Rig r;
        auto both = Frames::with(200, 150, {{PlasmaItem::Collar, QPoint(10, 10)}, {PlasmaItem::Ring, QPoint(100, 80)}});
        r.tick(both, 2); r.sound.played.clear();
        r.advance(mss(28, 30)); r.tick(both, 3);
        QCOMPARE(r.sound.combined, 1);
        for (auto &p : r.sound.played) QVERIFY(p.second != AlertKind::Warning);
    }
    void itemsWarningSomeSecondsApartShareTheCombinedSound() {
        Rig r;
        r.tick(r.withCollar, 2);
        r.advance(6s); // o anel entra 6 s depois do colar
        auto both = Frames::with(200, 150, {{PlasmaItem::Collar, QPoint(10, 10)}, {PlasmaItem::Ring, QPoint(100, 80)}});
        r.tick(both, 2); r.sound.played.clear();
        r.advance(mss(28, 20)); r.tick(both, 40);
        QCOMPARE(r.sound.combined, 1);
        for (auto &p : r.sound.played) QVERIFY(p.second != AlertKind::Warning);
    }
    void itemsWarningFarApartKeepTheirOwnSounds() {
        Rig r;
        r.tick(r.withCollar, 2);
        r.advance(mss(5, 0));
        auto both = Frames::with(200, 150, {{PlasmaItem::Collar, QPoint(10, 10)}, {PlasmaItem::Ring, QPoint(100, 80)}});
        r.tick(both, 2); r.sound.played.clear();
        r.advance(mss(23, 30)); r.tick(both, 2);
        QCOMPARE(r.sound.played, (std::vector<Played>{{PlasmaItem::Collar, AlertKind::Warning}}));
        r.advance(mss(5, 0)); r.tick(both, 2);
        QCOMPARE(r.sound.combined, 0);
        QVERIFY(contains(r.sound.played, {PlasmaItem::Ring, AlertKind::Warning}));
    }
    void previewPlaysEvenWithTheSwitchOff() {
        Rig r(false);
        r.monitor.preview(PlasmaItem::Collar, AlertKind::Removed);
        r.monitor.previewCombinedWarning();
        QCOMPARE(r.sound.played, (std::vector<Played>{{PlasmaItem::Collar, AlertKind::Removed}}));
        QCOMPARE(r.sound.combined, 1);
    }

    static PixelBuffer timed(PlasmaItem item, const QString &text) { return Frames::withTimers(48, 40, {{item, QPoint(2, 1), text}}); }

    void warningWhenTheGameShowsOneThirtyEvenIfOurClockDisagrees() {
        Rig r;
        r.tick(timed(PlasmaItem::Collar, "30m"), 2); r.sound.played.clear();
        r.advance(mss(5, 0)); // pelo nosso relogio ainda faltam 25 minutos
        r.tick(timed(PlasmaItem::Collar, "1m31"), 2);
        QVERIFY(r.sound.played.empty());
        r.tick(timed(PlasmaItem::Collar, "1m30"));
        QCOMPARE(r.sound.played, (std::vector<Played>{{PlasmaItem::Collar, AlertKind::Warning}}));
        QCOMPARE(r.monitor.read(PlasmaItem::Collar).gameText, QString("1m30"));
        r.tick(timed(PlasmaItem::Collar, "1m28"), 3);
        QCOMPARE(r.sound.played.size(), size_t(1));
    }
    void theOtherItemsTextDoesNotTriggerTheWrongWarning() {
        Rig r;
        auto both = Frames::withTimers(90, 40, {{PlasmaItem::Collar, QPoint(2, 1), "20m"}, {PlasmaItem::Ring, QPoint(46, 1), "1m30"}});
        r.tick(both, 5);
        QCOMPARE(r.sound.played, (std::vector<Played>{{PlasmaItem::Collar, AlertKind::Equipped}, {PlasmaItem::Ring, AlertKind::Equipped}, {PlasmaItem::Ring, AlertKind::Warning}}));
        QCOMPARE(r.monitor.read(PlasmaItem::Collar).gameText, QString("20m"));
        QCOMPARE(r.monitor.read(PlasmaItem::Ring).gameText, QString("1m30"));
    }
    void anUnreadableTimerIsLoggedWithTheDrawingOnceInAWhile() {
        Rig r;
        r.tick(timed(PlasmaItem::Collar, "1m3"), 40); // falta o ultimo digito: nao se adivinha
        int n = 0; for (auto &l : r.log) if (l.contains("texto do tempo ilegível")) n++;
        QCOMPARE(n, 1);
        QVERIFY(r.monitor.read(PlasmaItem::Collar).present);
        QVERIFY(r.monitor.read(PlasmaItem::Collar).gameText.isNull());
    }
    void anUnreadableTimerIsHandedToTheSinkOnTheFirstSightAndOnceAMinute() {
        Rig r;
        int calls = 0; PlasmaItem seen = PlasmaItem::Ring; int width = 0;
        r.monitor.setUnreadableSink([&](PlasmaItem item, const PixelBuffer &area) { calls++; seen = item; width = area.width(); });
        r.tick(timed(PlasmaItem::Collar, "1m3"), 130); // 65 s a 500 ms por leitura
        QCOMPARE(calls, 2); // na primeira leitura ilegivel e depois de 120 leituras
        QCOMPARE(seen, PlasmaItem::Collar);
        QCOMPARE(width, 48);
        r.tick(timed(PlasmaItem::Collar, "1m30"), 2); // legivel de novo: nada a guardar
        QCOMPARE(calls, 2);
    }
    void theLogTellsWhatHappened() {
        Rig r;
        r.monitor.tick(nullptr);
        r.tick(r.withCollar, 2);
        r.advance(mss(28, 30)); r.tick(r.withCollar);
        r.tick(r.empty, PlasmaMonitor::MissesToRemove);
        QVERIFY(r.log.contains("fonte: sem imagem do jogo"));
        QVERIFY(r.log.contains("fonte: lendo a captura do jogo"));
        auto idx = [&](const QString &prefix) { for (int i = 0; i < r.log.size(); i++) if (r.log[i].startsWith(prefix)) return i; return -1; };
        const int eq = idx("Collar of Red Plasma: equipado (restam 30:00"), wa = idx("Collar of Red Plasma: aviso (restam 1:"), rm = idx("Collar of Red Plasma: retirado");
        QVERIFY2(eq >= 0 && wa > eq && rm > wa, qPrintable(r.log.join(" | ")));
    }
    void aDisabledItemMakesNoSound() {
        Rig r(false);
        r.tick(r.withCollar, 4);
        QVERIFY(r.sound.played.empty());
        QVERIFY(!r.monitor.read(PlasmaItem::Collar).enabled);
        QCOMPARE(r.monitor.read(PlasmaItem::Collar).phase, PlasmaPhase::Idle);
    }
    void switchingAnItemOffForgetsItsCount() {
        Rig r;
        auto both = Frames::with(200, 150, {{PlasmaItem::Collar, QPoint(10, 10)}, {PlasmaItem::Ring, QPoint(100, 80)}});
        r.tick(both, 2);
        QCOMPARE(r.sound.played.size(), size_t(2));
        r.monitor.setEnabled(PlasmaItem::Collar, false);
        QCOMPARE(r.monitor.read(PlasmaItem::Collar).phase, PlasmaPhase::Idle);
        QCOMPARE(r.monitor.read(PlasmaItem::Ring).phase, PlasmaPhase::Equipped);
        r.monitor.setEnabled(PlasmaItem::Collar, true);
        r.tick(both, 2);
        QCOMPARE(r.sound.played.size(), size_t(3));
        QCOMPARE(r.sound.played.back().first, PlasmaItem::Collar);
    }
    void reportsWhyItCannotSee() {
        Rig r;
        r.monitor.tick(std::make_shared<const QList<PixelBuffer>>());
        QCOMPARE(r.monitor.source(), PlasmaSource::NoAreas);
        r.monitor.tick(nullptr);
        QCOMPARE(r.monitor.source(), PlasmaSource::NoObs);
        r.monitor.tick(frameOf(r.empty));
        QCOMPARE(r.monitor.source(), PlasmaSource::Reading);
        r.monitor.pause();
        QCOMPARE(r.monitor.source(), PlasmaSource::NoTibia);
    }
    void pauseFreezesTheCount() {
        Rig r;
        r.tick(r.withRing, 2); r.advance(mss(5, 0));
        r.monitor.pause(); r.advance(mss(60, 0));
        auto reading = r.monitor.read(PlasmaItem::Ring);
        QCOMPARE(reading.phase, PlasmaPhase::Paused);
        const double min = std::chrono::duration<double>(reading.remaining).count() / 60;
        QVERIFY(min >= 24 && min <= 25);
        QVERIFY(!reading.present);
    }
    void restartResetsToThirtyMinutes() {
        Rig r;
        r.tick(r.withRing, 2); r.advance(mss(12, 0));
        r.monitor.restart(PlasmaItem::Ring);
        QCOMPARE(r.monitor.read(PlasmaItem::Ring).remaining, mss(30, 0));
    }
};
QTEST_GUILESS_MAIN(PlasmaMonitorTest)
#include "tst_plasmamonitor.moc"
