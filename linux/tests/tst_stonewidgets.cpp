// Os controles desenhados a mao conferidos por pixels (offscreen): a interface de pedra tem que ficar igual a do app Windows.
#include "StoneWidgets.h"
#include "FramelessWindow.h"
#include <QApplication>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QtTest>

namespace {
QImage render(QWidget &w) {
    w.show();
    QTest::qWait(10);
    QEvent leave(QEvent::Leave); // o ponteiro do teste pode estar em cima: o desenho de repouso nao tem destaque
    QApplication::sendEvent(&w, &leave);
    return w.grab().toImage();
}
int distance(QColor a, QColor b) { return std::abs(a.red() - b.red()) + std::abs(a.green() - b.green()) + std::abs(a.blue() - b.blue()); }
}

class StoneWidgetsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { Theme::install(*qApp); }

    void lampColorsFollowTheState_data() {
        QTest::addColumn<int>("state"); QTest::addColumn<QColor>("color");
        QTest::newRow("procurando") << int(LampState::Searching) << Theme::LampRed;
        QTest::newRow("lendo") << int(LampState::Reading) << Theme::LampGreen;
        QTest::newRow("minimizado") << int(LampState::Minimized) << Theme::LampAmber;
    }
    void lampColorsFollowTheState() {
        QFETCH(int, state); QFETCH(QColor, color);
        StatusLamp lamp; lamp.resize(300, 36);
        lamp.set(LampState(state), "Lendo o Tibia", "Santizza");
        const QImage img = render(lamp);
        QCOMPARE(img.size(), QSize(300, 36));
        // o centro da lampada fica entre o tom claro (topo) e o escuro (base) da cor do estado
        QVERIFY2(distance(img.pixelColor(21, 18), color) < 150, qPrintable(img.pixelColor(21, 18).name()));
        QCOMPARE(img.pixelColor(150, 2), Theme::Plaque); // a placa escura
    }
    void switchFillsGoldWhenOnAndKeepsTheKnobSide() {
        AlertSwitch on, off;
        on.setChecked(true);
        const QImage a = render(on), b = render(off);
        QCOMPARE(a.size(), QSize(58, 26));
        QCOMPARE(a.pixelColor(10, 5), QColor(70, 62, 34));  // trilho ligado: dourado escuro (o botao fica a direita)
        QCOMPARE(b.pixelColor(45, 5), Theme::Plaque);       // desligado: placa escura (o botao fica a esquerda)
        QCOMPARE(a.pixelColor(0, 0), Theme::BevelDark);     // trilho afundado: sombra em cima e a esquerda
        QCOMPARE(a.pixelColor(57, 25), QColor(106, 106, 100));
        // o botao de pedra fica a direita quando ligado e a esquerda quando desligado
        QCOMPARE(a.pixelColor(50, 13), Theme::Surface);
        QCOMPARE(b.pixelColor(8, 13), Theme::Surface);
    }
    void switchTogglesWithClickAndSpace() {
        AlertSwitch sw;
        sw.show();
        QSignalSpy spy(&sw, &AlertSwitch::toggled);
        QTest::mouseClick(&sw, Qt::LeftButton);
        QVERIFY(sw.isChecked());
        sw.setFocus();
        QTest::keyClick(&sw, Qt::Key_Space);
        QVERIFY(!sw.isChecked());
        QCOMPARE(spy.count(), 2);
    }
    void stoneButtonHasTheBevel() {
        StoneButton button("Novo"); button.resize(72, 30);
        const QImage img = render(button);
        QCOMPARE(img.pixelColor(10, 0), Theme::BevelLight);   // brilho em cima
        QCOMPARE(img.pixelColor(0, 10), Theme::BevelLight);   // e a esquerda
        QCOMPARE(img.pixelColor(10, 29), Theme::BevelDark);   // sombra embaixo
        QCOMPARE(img.pixelColor(71, 10), Theme::BevelDark);   // e a direita
        QCOMPARE(img.pixelColor(10, 1), Theme::BevelMiddle);  // anel medio
        QCOMPARE(img.pixelColor(10, 2), Theme::BevelDark);    // anel escuro
        QCOMPARE(img.pixelColor(36, 8), Theme::Surface);      // corpo
    }
    void primaryButtonTextIsGoldAndDisabledIsMuted() {
        StoneButton primary("Editor", true), plain("Outro");
        primary.resize(120, 30); plain.resize(120, 30);
        auto hasColor = [](const QImage &img, QColor c) { for (int y = 8; y < 22; y++) for (int x = 20; x < 100; x++) if (img.pixelColor(x, y) == c) return true; return false; };
        QVERIFY(hasColor(render(primary), Theme::Gold));
        QVERIFY(!hasColor(render(plain), Theme::Gold));
        plain.setEnabled(false);
        QVERIFY(hasColor(render(plain), Theme::Muted));
    }
    void alertRowLayoutMatchesTheOriginal() {
        AlertRow row("Collar of Red Plasma", QImage(PlasmaInfo::spriteResource(PlasmaItem::Collar)).convertToFormat(QImage::Format_ARGB32));
        row.resize(576, AlertRow::RowHeight);
        row.setDetail("Equipado · 1m22 no jogo");
        row.toggle()->setChecked(true);
        const QImage img = render(row);
        QCOMPARE(img.size(), QSize(576, 46));
        QCOMPARE(img.pixelColor(300, 2), Theme::Plaque);
        QCOMPARE(img.pixelColor(575, 20), Theme::PlaqueEdge); // a borda da placa e o retangulo (0,0,w-1,h-1)
        QCOMPARE(img.pixelColor(574, 20), Theme::Plaque);
        QCOMPARE(img.pixelColor(12, 20), Theme::BevelDark);   // o encaixe do sprite (38x38, a 4 px da borda + 4 de folga)
        QCOMPARE(row.toggle()->geometry(), QRect(576 - 10 - 58, 10, 58, 26));
        // os tres icones de teste, 28x28, a esquerda do interruptor com 12 px de folga e 4 entre eles
        const auto buttons = row.findChildren<TestButton *>();
        QCOMPARE(buttons.size(), 3);
        QList<TestButton *> sorted = buttons;
        std::sort(sorted.begin(), sorted.end(), [](auto *a, auto *b) { return a->x() < b->x(); });
        QCOMPARE(sorted[2]->geometry(), QRect(row.toggle()->x() - 12 - 28, 9, 28, 28));
        QCOMPARE(sorted[1]->x(), sorted[2]->x() - 4 - 28);
        QCOMPARE(sorted[0]->x(), sorted[1]->x() - 4 - 28);
        QCOMPARE(sorted[0]->kind(), AlertKind::Equipped);
        QCOMPARE(sorted[1]->kind(), AlertKind::Warning);
        QCOMPARE(sorted[2]->kind(), AlertKind::Removed);
    }
    void disabledAlertDimsTheSprite() {
        const QImage sprite = QImage(PlasmaInfo::spriteResource(PlasmaItem::Collar)).convertToFormat(QImage::Format_ARGB32);
        AlertRow on("A", sprite), off("A", sprite);
        on.resize(300, 46); off.resize(300, 46);
        on.toggle()->setChecked(true);
        const QImage a = render(on), b = render(off);
        int brighter = 0;
        for (int y = 8; y < 38; y++) for (int x = 10; x < 44; x++) if (a.pixelColor(x, y).lightness() > b.pixelColor(x, y).lightness() + 5) brighter++;
        QVERIFY2(brighter > 20, "o sprite do alerta desligado deve ficar esmaecido");
    }
    void framelessWindowDrawsTheGoldFrameAndKeepsContentInsideIt() {
        FramelessWindow w; w.resize(640, 480);
        const QImage img = render(w);
        QCOMPARE(img.pixelColor(0, 100), QColor(66, 30, 8));          // contorno externo da moldura dourada
        QCOMPARE(img.pixelColor(2, 100), QColor(235, 192, 98));       // brilho no lado esquerdo
        QCOMPARE(img.pixelColor(639, 100), QColor(66, 30, 8));        // contorno externo na direita
        QCOMPARE(img.pixelColor(637, 100), QColor(198, 122, 37));     // segundo anel, na sombra
        QCOMPARE(w.contentsMargins(), QMargins(32, 84, 32, 28));
        QVERIFY(img.pixelColor(320, 240).lightness() > 40 && img.pixelColor(320, 240).lightness() < 70); // pedra
    }
    // Galeria para comparar a olho com docs/images/interface-preview.png: so grava se TSE_GALLERY=arquivo.png estiver definido.
    void gallery() {
        const QString path = qEnvironmentVariable("TSE_GALLERY");
        if (path.isEmpty()) QSKIP("defina TSE_GALLERY para gravar a galeria");
        FramelessWindow w; w.resize(640, 480);
        auto *layout = new QVBoxLayout(&w);
        layout->setContentsMargins(0, 0, 0, 0);
        auto *lamp = new StatusLamp; lamp->set(LampState::Reading, "Lendo o Tibia", "Santizza");
        layout->addWidget(lamp); layout->addSpacing(10);
        auto *buttons = new QHBoxLayout;
        buttons->addWidget(new StoneButton("Editor de áreas", true), 1); buttons->addSpacing(6); buttons->addWidget(new StoneButton("Sincronizar com OBS"), 1);
        layout->addLayout(buttons); layout->addSpacing(10);
        const QImage sprite = QImage(PlasmaInfo::spriteResource(PlasmaItem::Collar)).convertToFormat(QImage::Format_ARGB32);
        auto *a = new AlertRow("Collar of Red Plasma", sprite); a->setDetail("Equipado · 1m22 no jogo"); a->toggle()->setChecked(true);
        auto *b = new AlertRow("Ring of Red Plasma", QImage(PlasmaInfo::spriteResource(PlasmaItem::Ring)).convertToFormat(QImage::Format_ARGB32)); b->setDetail("Alerta desligado");
        layout->addWidget(a); layout->addSpacing(4); layout->addWidget(b); layout->addStretch();
        QVERIFY(render(w).save(path));
    }
};

QTEST_MAIN(StoneWidgetsTest)
#include "tst_stonewidgets.moc"
