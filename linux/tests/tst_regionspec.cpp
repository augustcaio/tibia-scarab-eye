// Porte de RegionSpecTests.cs, mais o formato JSON compartilhado com o app Windows.
#include "RegionSpec.h"
#include <QtTest>

class RegionSpecTest : public QObject {
    Q_OBJECT
    static RegionSpec sample() {
        RegionSpec s;
        s.name = "Vida e mana"; s.x = .1; s.y = .2; s.w = .3; s.h = .4;
        s.left = -100; s.top = -50; s.width = 300; s.height = 200; s.opacity = 80;
        return s;
    }

private slots:
    void crop_mapsNormalizedRegionToPixels() {
        QVERIFY(sample().isValid());
        QCOMPARE(sample().crop(QSize(1000, 500)), QRect(100, 100, 300, 200));
    }
    void isValid_rejectsNonFiniteCrop() {
        RegionSpec s = sample();
        s.w = std::nan("");
        QVERIFY(!s.isValid());
    }
    void isValid_rejectsOutOfRange() {
        RegionSpec s = sample();
        s.opacity = 10; QVERIFY(!s.isValid());
        s = sample(); s.x = .9; QVERIFY(!s.isValid());
        s = sample(); s.name = "  "; QVERIFY(!s.isValid());
    }
    void json_roundTrip() {
        RegionSpec s = sample();
        s.obsId = "abc"; s.hidden = true;
        auto back = RegionSpec::fromJson(s.toJson());
        QVERIFY(back.has_value());
        QVERIFY(back->sameAs(s));
    }
    void json_oldLayoutWithoutOpacityDefaultsTo100() {
        QJsonObject o = sample().toJson();
        o.remove("Opacity"); o.remove("Hidden"); o.remove("Locked");
        auto back = RegionSpec::fromJson(o);
        QVERIFY(back.has_value());
        QCOMPARE(back->opacity, 100);
        QVERIFY(!back->hidden && !back->locked);
    }
    void json_invalidIsRejected() {
        QJsonObject o = sample().toJson();
        o["W"] = -1;
        QVERIFY(!RegionSpec::fromJson(o).has_value());
    }
};

QTEST_APPLESS_MAIN(RegionSpecTest)
#include "tst_regionspec.moc"
