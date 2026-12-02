// Porte de TimerReaderTests.cs.
#include "Frames.h"
#include <QtTest>

class TimerReaderTest : public QObject {
    Q_OBJECT
    static TimerReading readUnder(PlasmaItem item, const QString &text, int w = 48, int h = 40) {
        auto area = Frames::withTimers(w, h, {{item, QPoint(2, 1), text}});
        QPoint at;
        const bool found = Frames::templ(item)->locate(area, &at);
        Q_ASSERT(found); Q_UNUSED(found);
        return TimerReader::read(area, at);
    }
private slots:
    void readsWhatTheGameWrites_data() {
        QTest::addColumn<QString>("text"); QTest::addColumn<int>("seconds"); QTest::addColumn<bool>("exact");
        QTest::newRow("1m28") << "1m28" << 88 << true;
        QTest::newRow("1m30") << "1m30" << 90 << true;
        QTest::newRow("1m05") << "1m05" << 65 << true;
        QTest::newRow("1m47") << "1m47" << 107 << true;
        QTest::newRow("1m58") << "1m58" << 118 << true;
        QTest::newRow("30m") << "30m" << 1800 << false;
        QTest::newRow("11m") << "11m" << 660 << false;
        QTest::newRow("2m") << "2m" << 120 << false;
    }
    void readsWhatTheGameWrites() {
        QFETCH(QString, text); QFETCH(int, seconds); QFETCH(bool, exact);
        auto r = readUnder(PlasmaItem::Collar, text);
        QVERIFY2(r.valid(), qPrintable(text));
        QCOMPARE(r.text, text); QCOMPARE(r.seconds, seconds); QCOMPARE(r.exact, exact);
    }
    void readsTheRingTooAndNothingWithoutText() {
        QCOMPARE(readUnder(PlasmaItem::Ring, "1m28").seconds, 88);
        QVERIFY(!readUnder(PlasmaItem::Ring, QString()).valid());
    }
    void aCharacterTheTableDoesNotHaveIsNotGuessed() {
        // Faltam os desenhos do 6 e do 9: "1m3" sem o ultimo digito nao pode virar "1m30" nem "1m3x".
        auto area = Frames::withTimers(48, 40, {{PlasmaItem::Collar, QPoint(2, 1), "1m3"}});
        QPoint at; Frames::templ(PlasmaItem::Collar)->locate(area, &at);
        QVERIFY(!TimerReader::read(area, at).valid());
    }
    void theNeighbourSlotTextDoesNotMixIn() {
        auto area = Frames::withTimers(80, 40, {{PlasmaItem::Collar, QPoint(2, 1), "1m28"}, {PlasmaItem::Ring, QPoint(42, 1), "1m47"}});
        QPoint c, r;
        QVERIFY(Frames::templ(PlasmaItem::Collar)->locate(area, &c));
        QVERIFY(Frames::templ(PlasmaItem::Ring)->locate(area, &r));
        QCOMPARE(TimerReader::read(area, c).seconds, 88);
        QCOMPARE(TimerReader::read(area, r).seconds, 107);
    }
    void parseRejectsShapesTheGameDoesNotUse_data() {
        QTest::addColumn<QString>("text");
        for (const char *t : {"", "m", "1m2", "1m234", "1m60", "10m30", "0m10", "12", "1m2m"}) QTest::newRow(*t ? t : "(vazio)") << QString(t);
    }
    void parseRejectsShapesTheGameDoesNotUse() { QFETCH(QString, text); QVERIFY(!TimerReader::parse(text).valid()); }

    void cooldownParseAlsoTakesPlainSeconds() {
        const TimerReading r = TimerReader::parseCooldown("12");
        QCOMPARE(r.seconds, 12); QVERIFY(r.exact);
        QCOMPARE(TimerReader::parseCooldown("1m05").seconds, 65);
        for (const char *t : {"", "60", "123", "+1", "1 "}) QVERIFY2(!TimerReader::parseCooldown(t).valid(), t);
    }

    void aRealCaptureOfTheSlotIsRead() {
        // As linhas de texto de "1m28" como saem do jogo (cliente real), com um brilho do sprite a mais no topo.
        const char *rows[] = {
            " .  ..    #          ....   ....      ",
            " . .##.    ..       .####. .####.     ",
            " ..###.. ......... .##..##.##..##.    ",
            " . .##. .#####.###. ....##.##..##.    ",
            " . .##. .##..##..##....##. .####.     ",
            " . .##. .##..##..##. .##...##..##.    ",
            " . .##. .##..##..##..##. ..##..##.    ",
            " . .##. .##..##..##.##.....##..##.    ",
            " ..####..##..##..##.######..####.     ",
        };
        std::vector<uint8_t> bytes(38 * 40 * 4);
        for (size_t i = 0; i < bytes.size(); i += 4) { bytes[i] = 28; bytes[i + 1] = 60; bytes[i + 2] = 30; bytes[i + 3] = 255; }
        for (int y = 0; y < 9; y++)
            for (int x = 0; x < 38; x++) {
                const char c = x < int(strlen(rows[y])) ? rows[y][x] : ' ';
                const size_t at = (size_t(22 + y - 1) * 38 + x) * 4;
                if (c == '#') { bytes[at] = 205; bytes[at + 1] = 208; bytes[at + 2] = 205; }
                else if (c == '.') { bytes[at] = 2; bytes[at + 1] = 4; bytes[at + 2] = 2; }
            }
        PixelBuffer area(38, 40, bytes);
        auto r = TimerReader::read(area, QPoint(1, 1));
        QCOMPARE(r.text, QString("1m28"));
        QCOMPARE(r.seconds, 88);
    }

    // Capturas reais do cliente Linux (Collar/Ring de Red Plasma no inventario): o texto do tempo como o jogo o desenha, com os
    // pixels claros do sprite vazando para a faixa do texto. Os quatro slots estao a 37 px um do outro.
    void realClientSlotsAreRead_data() {
        QTest::addColumn<int>("slot"); QTest::addColumn<QString>("text"); QTest::addColumn<int>("seconds"); QTest::addColumn<bool>("exact");
        QTest::newRow("29m") << 0 << "29m" << 1740 << false;
        QTest::newRow("1m20") << 1 << "1m20" << 80 << true;
        QTest::newRow("1m22") << 2 << "1m22" << 82 << true;
        QTest::newRow("30m") << 3 << "30m" << 1800 << false;
    }
    void realClientSlotsAreRead() {
        QFETCH(int, slot); QFETCH(QString, text); QFETCH(int, seconds); QFETCH(bool, exact);
        const QImage sheet(QStringLiteral(TSE_TEST_DATA "/real-plasma-slots.png"));
        QVERIFY(!sheet.isNull());
        const PixelBuffer area = PixelBuffer::fromImage(sheet.copy(slot * 37, 0, 42, sheet.height()));
        QPoint at;
        QVERIFY(Frames::templ(PlasmaItem::Collar)->locate(area, &at));
        const TimerReading r = TimerReader::read(area, at);
        QVERIFY2(r.valid(), qPrintable(TimerReader::describe(area)));
        QCOMPARE(r.text, text); QCOMPARE(r.seconds, seconds); QCOMPARE(r.exact, exact);
    }
    // Outros itens com tempo na mesma fonte (anel e bracelete): confirmam os digitos 2, 3, 4 e 5 contra o cliente real.
    void otherRealTimersUseTheSameFont() {
        const QImage sheet(QStringLiteral(TSE_TEST_DATA "/real-other-timers.png"));
        QVERIFY(!sheet.isNull());
        const PixelBuffer area = PixelBuffer::fromImage(sheet);
        const QString text = TimerReader::readText(area, QRect(0, 0, area.width(), area.height()));
        QVERIFY2(text.contains("25m"), qPrintable(text));
        QVERIFY2(text.contains("2m34"), qPrintable(text));
    }
};
QTEST_GUILESS_MAIN(TimerReaderTest)
#include "tst_timerreader.moc"
