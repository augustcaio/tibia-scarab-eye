// Porte de TibiaLocatorTests.cs.
#include "TibiaTitle.h"
#include <QtTest>

class TibiaTitleTest : public QObject {
    Q_OBJECT
private slots:
    void parse_data() {
        QTest::addColumn<QString>("title"); QTest::addColumn<bool>("ok"); QTest::addColumn<QString>("character");
        QTest::newRow("a") << "Tibia - Santizza" << true << "Santizza";
        QTest::newRow("b") << "Tibia - Nome com espaco" << true << "Nome com espaco";
        QTest::newRow("c") << "Tibia" << true << "";
        QTest::newRow("d") << "Tibia - " << true << "";
        QTest::newRow("e") << "tibia - Santizza" << false << "";
        QTest::newRow("f") << "Tibia Scarab Eye" << false << "";
        QTest::newRow("g") << "Editor de áreas • Tibia Scarab Eye" << false << "";
        QTest::newRow("h") << "Wiki - Tibia - Google Chrome" << false << "";
        QTest::newRow("i") << "" << false << "";
    }
    void parse() {
        QFETCH(QString, title); QFETCH(bool, ok); QFETCH(QString, character);
        QString who;
        QCOMPARE(TibiaTitle::parse(title, &who), ok);
        QCOMPARE(who, character);
    }
    void clientProcess() {
        QVERIFY(TibiaTitle::isClientProcess("client"));
        QVERIFY(TibiaTitle::isClientProcess("Client"));
        QVERIFY(!TibiaTitle::isClientProcess("chrome"));
        QVERIFY(!TibiaTitle::isClientProcess("client_launcher"));
        QVERIFY(!TibiaTitle::isClientProcess(""));
    }
};
QTEST_APPLESS_MAIN(TibiaTitleTest)
#include "tst_tibiatitle.moc"
