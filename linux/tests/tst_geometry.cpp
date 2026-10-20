// Porte de GeometryTests.cs e GeometrySquareTests.cs: o comportamento do app Windows e a especificacao.
#include "Geometry.h"
#include <QtTest>

using namespace Geometry;
Q_DECLARE_METATYPE(Geometry::AlignKind)

class GeometryTest : public QObject {
    Q_OBJECT
    const QList<QRect> pair{QRect(10, 10, 20, 20), QRect(50, 40, 30, 10)};

private slots:
    void fit_preservesAspectAndCenters() {
        QCOMPARE(fit(QSize(400, 200), QRect(10, 20, 300, 300)), QRect(10, 95, 300, 150));
    }

    void snapToGrid_data() {
        QTest::addColumn<int>("x"); QTest::addColumn<int>("y"); QTest::addColumn<int>("ex"); QTest::addColumn<int>("ey");
        QTest::newRow("a") << 213 << 177 << 224 << 192;
        QTest::newRow("b") << 100 << 100 << 96 << 96;
        QTest::newRow("origin") << 0 << 0 << 0 << 0;
    }
    void snapToGrid() {
        QFETCH(int, x); QFETCH(int, y); QFETCH(int, ex); QFETCH(int, ey);
        QCOMPARE(Geometry::snapToGrid(QPoint(x, y), 32), QPoint(ex, ey));
    }
    void snapToGrid_withoutCellKeepsLocation() { QCOMPARE(Geometry::snapToGrid(QPoint(7, 9), 0), QPoint(7, 9)); }

    void clampInside_data() {
        QTest::addColumn<int>("x"); QTest::addColumn<int>("y"); QTest::addColumn<int>("ex"); QTest::addColumn<int>("ey");
        QTest::newRow("neg") << -30 << -5 << 0 << 0;
        QTest::newRow("over") << 600 << 470 << 440 << 380;
        QTest::newRow("in") << 50 << 60 << 50 << 60;
    }
    void clampInside() {
        QFETCH(int, x); QFETCH(int, y); QFETCH(int, ex); QFETCH(int, ey);
        QCOMPARE(Geometry::clampInside(QRect(x, y, 200, 100), QSize(640, 480)), QRect(ex, ey, 200, 100));
    }
    void clampInside_largerThanBoundsSitsAtOrigin() {
        QCOMPARE(Geometry::clampInside(QRect(40, 40, 900, 700), QSize(640, 480)), QRect(0, 0, 900, 700));
    }

    void snapToSlots_data() {
        QTest::addColumn<int>("length"); QTest::addColumn<int>("max"); QTest::addColumn<int>("expected");
        for (auto row : std::initializer_list<std::array<int, 3>>{{1, 1000, 34}, {34, 1000, 34}, {50, 1000, 34}, {52, 1000, 70}, {70, 1000, 70},
                 {100, 1000, 106}, {106, 1000, 106}, {400, 1000, 394}, {400, 100, 70}, {400, 34, 34}, {400, 20, 20}})
            QTest::newRow(qPrintable(QString("%1/%2").arg(row[0]).arg(row[1]))) << row[0] << row[1] << row[2];
    }
    void snapToSlots() {
        QFETCH(int, length); QFETCH(int, max); QFETCH(int, expected);
        QCOMPARE(Geometry::snapToSlots(length, max), expected);
    }

    void slotBlock_snapsEachSideAndGrowsInDragDirection() {
        const QSize source(640, 480);
        QCOMPARE(slotBlock(QPoint(100, 100), QPoint(250, 160), source, false), QRect(100, 100, 142, 70));
        QCOMPARE(slotBlock(QPoint(300, 300), QPoint(150, 290), source, false), QRect(158, 266, 142, 34));
    }
    void slotBlock_squareUsesLongestSide() {
        QCOMPARE(slotBlock(QPoint(100, 100), QPoint(250, 130), QSize(640, 480), true), QRect(100, 100, 142, 142));
    }
    void slotBlock_emptyWithoutDragAndNeverLeavesSource() {
        const QSize source(640, 480);
        QVERIFY(slotBlock(QPoint(20, 20), QPoint(20, 20), source, false).isNull());
        QCOMPARE(slotBlock(QPoint(630, 470), QPoint(700, 600), source, false), QRect(630, 470, 10, 10));
    }

    void align_data() {
        QTest::addColumn<AlignKind>("kind");
        QTest::addColumn<QPoint>("a"); QTest::addColumn<QPoint>("b");
        QTest::newRow("left") << AlignKind::Left << QPoint(10, 10) << QPoint(10, 40);
        QTest::newRow("right") << AlignKind::Right << QPoint(60, 10) << QPoint(50, 40);
        QTest::newRow("centerH") << AlignKind::CenterH << QPoint(35, 10) << QPoint(30, 40);
        QTest::newRow("top") << AlignKind::Top << QPoint(10, 10) << QPoint(50, 10);
        QTest::newRow("bottom") << AlignKind::Bottom << QPoint(10, 30) << QPoint(50, 40);
        QTest::newRow("middleV") << AlignKind::MiddleV << QPoint(10, 20) << QPoint(50, 25);
    }
    void align() {
        QFETCH(AlignKind, kind); QFETCH(QPoint, a); QFETCH(QPoint, b);
        auto aligned = Geometry::align(pair, kind);
        QCOMPARE(aligned[0].topLeft(), a);
        QCOMPARE(aligned[1].topLeft(), b);
        QCOMPARE(aligned[0].size(), pair[0].size());
    }

    void distribute_keepsEndsAndEvensGaps() {
        auto spread = Geometry::distribute({QRect(100, 0, 10, 10), QRect(0, 0, 10, 10), QRect(30, 0, 10, 10)}, true);
        QCOMPARE(spread[0].x(), 100); QCOMPARE(spread[1].x(), 0); QCOMPARE(spread[2].x(), 50);
    }
    void distribute_needsThree() { QCOMPARE(Geometry::distribute(pair, true), pair); }

    void snapToEdges_pullsEdgesAndReportsGuides() {
        QList<int> v, h;
        QPoint d = snapToEdges(QRect(100, 100, 50, 50), {QRect(153, 50, 40, 40)}, 6, &v, &h);
        QCOMPARE(d, QPoint(3, 0));
        QCOMPARE(v, QList<int>{153});
        QVERIFY(h.isEmpty());
    }
    void snapToEdges_reportsCenteredGuidesAndIgnoresFarOnes() {
        QList<int> v, h;
        QCOMPARE(snapToEdges(QRect(0, 0, 40, 40), {QRect(10, 100, 20, 10)}, 6, &v, &h), QPoint(0, 0));
        QCOMPARE(v, QList<int>{20});
        v.clear();
        QCOMPARE(snapToEdges(QRect(0, 0, 40, 40), {QRect(300, 300, 20, 10)}, 6, &v, &h), QPoint(0, 0));
        QVERIFY(v.isEmpty());
    }

    void square_staysSquareInsideSourceInAnyDirection_data() {
        QTest::addColumn<QPoint>("end");
        for (QPoint p : {QPoint(500, 300), QPoint(100, 300), QPoint(500, 100), QPoint(100, 100), QPoint(2000, 2000), QPoint(-2000, -2000)})
            QTest::newRow(qPrintable(QString("%1,%2").arg(p.x()).arg(p.y()))) << p;
    }
    void square_staysSquareInsideSourceInAnyDirection() {
        QFETCH(QPoint, end);
        const QSize source(640, 480);
        QRect s = Geometry::square(QPoint(320, 240), end, source);
        QCOMPARE(s.width(), s.height());
        QVERIFY(s.width() > 0);
        QVERIFY(QRect(QPoint(0, 0), source).contains(s));
    }
    void square_clampsAtBoundary() { QCOMPARE(Geometry::square(QPoint(630, 470), QPoint(700, 600), QSize(640, 480)), QRect(630, 470, 10, 10)); }
    void square_emptyForClick() { QVERIFY(Geometry::square(QPoint(20, 20), QPoint(20, 20), QSize(640, 480)).isNull()); }

    void restore_keepsOverlayInsideScreen() {
        const QRect screen(0, 0, 1600, 900);
        QCOMPARE(Geometry::restore(QRect(1550, 880, 100, 50), screen), QRect(1500, 850, 100, 50));
        QCOMPARE(Geometry::restore(QRect(-40, -10, 100, 50), screen), QRect(0, 0, 100, 50));
        QCOMPARE(Geometry::restore(QRect(0, 0, 5000, 50), screen), QRect(0, 0, 1600, 50));
    }
};

QTEST_APPLESS_MAIN(GeometryTest)
#include "tst_geometry.moc"
