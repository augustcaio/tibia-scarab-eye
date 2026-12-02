#include "Overlay.h"
#include <QPainter>
#include <QtTest>

// A overlay inteira entra com a opacidade uma vez so: o fundo aparece na proporcao certa, sem a borda cinza por baixo.
class TestOverlay : public QObject {
    Q_OBJECT
    static QImage render(int opacity, QColor bg) {
        RegionSpec spec; spec.width = 40; spec.height = 40; spec.opacity = opacity;
        QImage game(40, 40, QImage::Format_RGB32); game.fill(QColor(200, 40, 10));
        QImage out(46, 46, QImage::Format_ARGB32_Premultiplied); out.fill(bg);
        QPainter p(&out);
        Overlay::paint(p, out.rect(), game, spec);
        return out;
    }
    static void near(QColor a, QColor b) {
        QVERIFY2(qAbs(a.red() - b.red()) <= 2 && qAbs(a.green() - b.green()) <= 2 && qAbs(a.blue() - b.blue()) <= 2,
                 qPrintable(a.name() + " != " + b.name()));
    }
private slots:
    void opaqueAtFull() {
        const QImage img = render(100, Qt::white);
        near(img.pixelColor(20, 20), QColor(200, 40, 10));
        near(img.pixelColor(0, 0), QColor(0x15, 0x16, 0x16));
    }
    void halfBlendsWithBackground() {
        const QColor bg(0, 100, 220);
        const QImage img = render(50, bg);
        near(img.pixelColor(20, 20), QColor(100, 70, 115)); // (200,40,10)/2 + (0,100,220)/2
        near(img.pixelColor(2, 2), QColor(37, 89, 150));    // borda do meio (74,79,79)/2 + fundo/2
    }
};

QTEST_MAIN(TestOverlay)
#include "tst_overlay.moc"
