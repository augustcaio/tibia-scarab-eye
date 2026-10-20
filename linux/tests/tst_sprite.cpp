// Porte de SpriteTemplateTests.cs.
#include "Frames.h"
#include <QtTest>

class SpriteTest : public QObject {
    Q_OBJECT
    const QRect whole{0, 0, 200, 150};
    static PixelBuffer noisy(const PixelBuffer &f, int amount) {
        auto bytes = f.bytes();
        for (size_t i = 0; i < bytes.size(); i += 4)
            for (int c = 0; c < 3; c++) bytes[i + c] = uint8_t(std::clamp(int(bytes[i + c]) + (((i / 4) + c) % 2 == 0 ? amount : -amount), 0, 255));
        return PixelBuffer(f.width(), f.height(), bytes);
    }
private slots:
    void embeddedSpritesLoad32WideWithTopRowsOnly() {
        for (PlasmaItem item : PlasmaInfo::All) {
            auto t = Frames::templ(item);
            QVERIFY(t);
            QCOMPARE(t->width(), 32); QCOMPARE(t->height(), SpriteTemplate::SpriteRows);
            QVERIFY(t->opaquePixels() >= 64 && t->opaquePixels() < 32 * SpriteTemplate::SpriteRows);
        }
    }
    void findsTheSpriteWhereverItIs_data() {
        QTest::addColumn<int>("item"); QTest::addColumn<int>("x"); QTest::addColumn<int>("y");
        QTest::newRow("a") << 0 << 0 << 0; QTest::newRow("b") << 0 << 57 << 31;
        QTest::newRow("corner") << 1 << 168 << 118; QTest::newRow("d") << 1 << 3 << 90;
    }
    void findsTheSpriteWhereverItIs() {
        QFETCH(int, item); QFETCH(int, x); QFETCH(int, y);
        auto it = PlasmaItem(item);
        QVERIFY(Frames::templ(it)->find(Frames::with(200, 150, {{it, QPoint(x, y)}}), whole));
    }
    void notFoundInEmptyFrame() {
        for (PlasmaItem item : PlasmaInfo::All) QVERIFY(!Frames::templ(item)->find(Frames::empty(), whole));
    }
    void collarAndRingAreNotMistaken() {
        QVERIFY(!Frames::templ(PlasmaItem::Collar)->find(Frames::with(200, 150, {{PlasmaItem::Ring, QPoint(40, 40)}}), whole));
        QVERIFY(!Frames::templ(PlasmaItem::Ring)->find(Frames::with(200, 150, {{PlasmaItem::Collar, QPoint(40, 40)}}), whole));
    }
    void bothInTheSameFrame() {
        auto f = Frames::with(200, 150, {{PlasmaItem::Collar, QPoint(10, 10)}, {PlasmaItem::Ring, QPoint(100, 80)}});
        QVERIFY(Frames::templ(PlasmaItem::Collar)->find(f, whole));
        QVERIFY(Frames::templ(PlasmaItem::Ring)->find(f, whole));
    }
    void onlyLooksInsideTheGivenAreas() {
        auto f = Frames::with(200, 150, {{PlasmaItem::Ring, QPoint(120, 90)}});
        auto t = Frames::templ(PlasmaItem::Ring);
        QVERIFY(!t->find(f, QRect(0, 0, 80, 60)));
        QVERIFY(t->find(f, QList<QRect>{QRect(0, 0, 80, 60), QRect(110, 80, 60, 60)}));
    }
    void aSlightlyOffAreaStillFindsTheSlot() {
        auto f = Frames::with(200, 150, {{PlasmaItem::Collar, QPoint(100, 60)}});
        QVERIFY(Frames::templ(PlasmaItem::Collar)->find(f, QRect(102, 62, 34, 34)));
    }
    void toleratesSmallColorDifferences() {
        auto f = noisy(Frames::with(200, 150, {{PlasmaItem::Ring, QPoint(30, 30)}}), 10);
        QVERIFY(Frames::templ(PlasmaItem::Ring)->find(f, whole));
    }
    void timerTextOverTheBottomDoesNotHideTheItem() {
        for (const char *text : {"30m", "1m58", "1m28"})
            QVERIFY(Frames::templ(PlasmaItem::Collar)->findIn(Frames::withTimers(60, 50, {{PlasmaItem::Collar, QPoint(5, 3), text}})));
    }
    void locateGivesTheBestPosition() {
        auto f = Frames::with(120, 80, {{PlasmaItem::Ring, QPoint(47, 21)}});
        QPoint at;
        QVERIFY(Frames::templ(PlasmaItem::Ring)->locate(f, &at));
        QCOMPARE(at, QPoint(47, 21));
        QVERIFY(!Frames::templ(PlasmaItem::Collar)->locate(f, &at));
    }
    void areaSmallerThanTheSpriteFindsNothing() {
        auto f = Frames::with(200, 150, {{PlasmaItem::Ring, QPoint(30, 30)}});
        QVERIFY(!Frames::templ(PlasmaItem::Ring)->find(f, QRect(30, 30, 20, 20)));
    }
};
QTEST_GUILESS_MAIN(SpriteTest)
#include "tst_sprite.moc"
