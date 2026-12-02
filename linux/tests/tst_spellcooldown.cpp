// O alerta do Exori Amp Kor: o icone claro no slot e "pronta"; escurecido (recarga) nao bate.
#include "SpellCooldownMonitor.h"
#include <QPainter>
#include <QtTest>

namespace {
// Um slot da barra de acoes com o icone da magia; 'light' < 1 escurece o icone como na recarga.
PixelBuffer slot(double light) {
    QImage icon = SpellCooldownMonitor::icon().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < icon.height(); y++)
        for (int x = 0; x < icon.width(); x++) {
            const QColor c = icon.pixelColor(x, y);
            icon.setPixelColor(x, y, QColor(int(c.red() * light), int(c.green() * light), int(c.blue() * light)));
        }
    QImage image(48, 44, QImage::Format_ARGB32);
    image.fill(QColor(30, 30, 28));
    QPainter(&image).drawImage(QPoint(6, 5), icon);
    return PixelBuffer::fromImage(image);
}
// Escreve 'text' com a fonte do jogo (claro com contorno escuro), um pixel entre os caracteres, a partir de 'at'.
PixelBuffer withText(const PixelBuffer &slot, QPoint at, const QString &text) {
    QImage image(slot.data(), slot.width(), slot.height(), slot.width() * 4, QImage::Format_ARGB32);
    image = image.copy();
    int x = at.x();
    for (QChar ch : text) {
        const QStringList rows = TimerReader::rows(ch);
        for (int y = 0; y < rows.size(); y++)
            for (int i = 0; i < rows[y].size(); i++)
                image.setPixelColor(x + i, at.y() + y, rows[y][i] == '#' ? QColor(205, 208, 205) : QColor(2, 4, 2));
        x += int(rows[0].size()) + 1;
    }
    return PixelBuffer::fromImage(image);
}
SpellCooldownMonitor::Frame frameOf(const PixelBuffer &p) { return std::make_shared<const PixelBuffer>(p); }
// A captura real (1600x900, recorte em +360+640) com a magia pronta: o icone fica em (52,7) no recorte.
QImage realBar() { return QImage(TSE_TEST_DATA "/real-action-bar.png").convertToFormat(QImage::Format_ARGB32); }
const QRect RealSlot(52, 7, 32, 32);
// O slot da magia escurecido como na recarga (x0.4), ou apagado.
QImage withSlot(QImage image, double light) {
    for (int y = RealSlot.top(); y <= RealSlot.bottom(); y++)
        for (int x = RealSlot.left(); x <= RealSlot.right(); x++) {
            const QColor c = image.pixelColor(x, y);
            image.setPixelColor(x, y, QColor(int(c.red() * light), int(c.green() * light), int(c.blue() * light)));
        }
    return image;
}
// A barra colada num quadro preto do tamanho da tela, onde estava na captura.
PixelBuffer screen(const QImage &bar) {
    QImage image(1600, 900, QImage::Format_ARGB32);
    image.fill(Qt::black);
    QPainter(&image).drawImage(360, 640, bar);
    return PixelBuffer::fromImage(image);
}
QPoint locate(const PixelBuffer &f) {
    QPoint at(-1, -1);
    return SpellCooldownMonitor::executionersThrow()->locateQuick(f, QRect(0, 0, f.width(), f.height()), &at) ? at : QPoint(-1, -1);
}

struct Rig {
    int played = 0;
    QStringList log;
    int unreadable = 0;
    PixelBuffer ready = slot(1.0), cooldown = slot(0.4);
    SpellCooldownMonitor monitor{SpellCooldownMonitor::executionersThrow(), [this] { played++; }, [this](const QString &m) { log << m; }};
    explicit Rig(bool enabled = true) { monitor.setEnabled(enabled); monitor.setUnreadableSink([this](const PixelBuffer &) { unreadable++; }); }
    void tick(const PixelBuffer &f, int times = 1) { for (int i = 0; i < times; i++) monitor.tick(frameOf(f)); }
    // Ve a magia pronta (sem som) e entra em recarga: o comeco de quase todo teste.
    void toCooldown() { tick(ready, PlasmaMonitor::HitsToEquip); tick(cooldown, PlasmaMonitor::MissesToRemove); }
};
}

class SpellCooldownTest : public QObject {
    Q_OBJECT
private slots:
    void theSpriteLoads() { QVERIFY(SpellCooldownMonitor::executionersThrow()); }
    void playsOnceWhenTheSpellComesBack() {
        Rig r;
        r.toCooldown();
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Cooldown);
        r.tick(r.ready, PlasmaMonitor::HitsToEquip - 1);
        QCOMPARE(r.played, 0);
        r.tick(r.ready);
        QCOMPARE(r.played, 1);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Ready);
        r.tick(r.ready, 10);
        QCOMPARE(r.played, 1);
        r.tick(r.cooldown, PlasmaMonitor::MissesToRemove); r.tick(r.ready, PlasmaMonitor::HitsToEquip);
        QCOMPARE(r.played, 2);
        QVERIFY(r.log.contains("Exori Amp Kor: pronta"));
    }
    void aDarkenedIconIsCooldown() {
        Rig r;
        r.tick(r.ready, 2);
        r.tick(r.cooldown, PlasmaMonitor::MissesToRemove);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Cooldown);
    }
    void readyAtStartUpIsSilent() {
        Rig r;
        r.tick(r.ready, 5);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Ready);
        QCOMPARE(r.played, 0);
    }
    void aSingleBadFrameDoesNotCount() {
        Rig r;
        r.toCooldown();
        r.tick(r.ready); r.tick(r.cooldown); r.tick(r.ready);
        QCOMPARE(r.played, 0);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Cooldown);
    }
    void theSameFrameIsOneReading() {
        Rig r;
        r.toCooldown();
        auto f = frameOf(r.ready);
        for (int i = 0; i < 5; i++) r.monitor.tick(f);
        QCOMPARE(r.played, 0);
    }
    void disabledMakesNoSound() {
        Rig r(false);
        r.tick(r.cooldown, 3); r.tick(r.ready, 3);
        QCOMPARE(r.played, 0);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Unknown);
    }
    void nullAndEmptyFramesChangeNothing() {
        Rig r;
        r.toCooldown();
        for (int i = 0; i < 5; i++) { r.monitor.tick(nullptr); r.monitor.tick(std::make_shared<const PixelBuffer>()); }
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Cooldown);
        r.tick(r.ready, 2);
        QCOMPARE(r.played, 1);
    }
    void afterAPauseTheFirstSightIsSilent() {
        Rig r;
        r.toCooldown();
        r.monitor.pause();
        r.tick(r.ready, 3);
        QCOMPARE(r.played, 0);
    }
    void readsTheTimeWhereTheIconWasReady() {
        Rig r;
        r.tick(r.ready, 2);
        const PixelBuffer twelve = withText(r.cooldown, QPoint(14, 27), "12");
        r.tick(twelve, PlasmaMonitor::MissesToRemove);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Cooldown);
        QCOMPARE(r.monitor.gameText(), QString("12"));
        QCOMPARE(r.log.count("Exori Amp Kor: tempo do jogo 12"), 1);
        QCOMPARE(r.unreadable, 0);
        r.tick(r.ready, PlasmaMonitor::HitsToEquip);
        QCOMPARE(r.played, 1);
        QVERIFY(r.monitor.gameText().isNull());
    }
    void anUnreadableTimeGoesToTheSinkOnce() {
        Rig r;
        r.tick(r.ready, 2);
        r.tick(r.cooldown, PlasmaMonitor::MissesToRemove);
        QCOMPARE(r.unreadable, 1);
        r.tick(r.cooldown);
        QCOMPARE(r.unreadable, 1);
        QVERIFY(r.monitor.gameText().isNull());
    }
    void neverSeenReadyStaysUnknown() {
        Rig r;
        r.tick(r.cooldown, 10);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Unknown);
        QCOMPARE(r.unreadable, 0);
        QVERIFY(!r.log.contains("Exori Amp Kor: em recarga"));
    }

    // Na captura real: o atalho "Ç" esta no canto do icone e nao atrapalha.
    void realBarFindsTheSpell() { QCOMPARE(locate(PixelBuffer::fromImage(realBar())), RealSlot.topLeft()); }
    void realBarDarkenedIsNotFound() { QCOMPARE(locate(PixelBuffer::fromImage(withSlot(realBar(), 0.4))), QPoint(-1, -1)); }
    void realBarNoOtherSlotMatches() { QCOMPARE(locate(PixelBuffer::fromImage(withSlot(realBar(), 0.0))), QPoint(-1, -1)); }
    void realScreenAutoLocate() {
        QCOMPARE(locate(screen(realBar())), RealSlot.topLeft() + QPoint(360, 640));
        Rig r;
        r.ready = screen(realBar());
        r.cooldown = screen(withSlot(realBar(), 0.4));
        r.tick(r.ready, PlasmaMonitor::HitsToEquip);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Ready);
        r.tick(r.cooldown, PlasmaMonitor::MissesToRemove);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Cooldown);
        r.tick(r.ready, PlasmaMonitor::HitsToEquip + 5);
        QCOMPARE(r.played, 1);
    }
    void realScreenWithoutTheIconStaysUnknown() {
        Rig r;
        r.tick(screen(withSlot(realBar(), 0.0)), 3 * SpellCooldownMonitor::SearchEvery);
        r.tick(screen(withSlot(realBar(), 0.4)), 3 * SpellCooldownMonitor::SearchEvery);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Unknown);
        QCOMPARE(r.played, 0);
    }
    // Sem o icone no ponto lembrado, a busca no quadro inteiro so roda a cada SearchEvery leituras; ela acha o icone que mudou de lugar.
    void movedIconIsFoundAgain() {
        Rig r;
        r.ready = screen(realBar());
        r.tick(r.ready, PlasmaMonitor::HitsToEquip);
        QImage moved(1600, 900, QImage::Format_ARGB32);
        moved.fill(Qt::black);
        QPainter(&moved).drawImage(100, 50, realBar());
        r.tick(PixelBuffer::fromImage(moved), PlasmaMonitor::MissesToRemove + 1);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Ready);
        QCOMPARE(r.played, 0);
        r.tick(screen(withSlot(realBar(), 0.4)), PlasmaMonitor::MissesToRemove);
        QCOMPARE(r.monitor.state(), SpellCooldownMonitor::State::Cooldown);
    }
    void fullSearchTime() {
        const PixelBuffer f = screen(realBar());
        const auto sprite = SpellCooldownMonitor::executionersThrow();
        QPoint at;
        QElapsedTimer t;
        t.start();
        for (int i = 0; i < 10; i++) QVERIFY(sprite->locateQuick(f, QRect(0, 0, f.width(), f.height()), &at));
        QCOMPARE(at, RealSlot.topLeft() + QPoint(360, 640));
        qInfo("busca no quadro 1600x900: %.1f ms", t.nsecsElapsed() / 1e7);
    }
};
QTEST_GUILESS_MAIN(SpellCooldownTest)
#include "tst_spellcooldown.moc"
