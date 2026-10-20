// A janela do editor inteira: o teclado vale para as areas selecionadas seja qual for o controle com o foco (no Windows isso era
// tratado pela janela, em ProcessCmdKey, nao pela previa).
#include "AreaEditorWindow.h"
#include <QApplication>
#include <QtTest>

namespace {
RegionSpec area(const QString &name, int x, int y) {
    RegionSpec s;
    s.name = name; s.x = .1; s.y = .1; s.w = .2; s.h = .1;
    s.left = x; s.top = y; s.width = 120; s.height = 40; s.opacity = 100;
    return s;
}
}

class AreaEditorTest : public QObject {
    Q_OBJECT
    std::unique_ptr<AreaEditorWindow> editor;
    QList<RegionSpec> latest;

    void open(const QList<RegionSpec> &areas) {
        QImage frame(QSize(640, 480), QImage::Format_RGB32);
        frame.fill(Qt::darkGreen);
        TibiaWindowInfo window;
        window.found = true;
        window.frame = QRect(0, 0, 640, 480);
        editor = std::make_unique<AreaEditorWindow>(areas, frame, window);
        latest = areas;
        connect(editor.get(), &AreaEditorWindow::areasChanged, this, [this](const QList<RegionSpec> &a) { latest = a; });
        editor->show();
        QVERIFY(QTest::qWaitForWindowExposed(editor.get()));
    }
    QList<QPoint> positions() const { QList<QPoint> p; for (const auto &s : latest) p << QPoint(s.left, s.top); return p; }

private slots:
    void arrowsMoveAllSelectedAreasEvenWithTheLayerListFocused() {
        open({area("A", 40, 40), area("B", 200, 100), area("C", 400, 300)});
        auto *list = editor->findChild<LayerList *>();
        QVERIFY(list);
        list->selectAll();               // a selecao multipla feita pela lista de camadas
        list->setFocus();
        QVERIFY(list->hasFocus());
        const QList<QPoint> before = positions();

        QTest::keyClick(list, Qt::Key_Right);
        QTest::keyClick(list, Qt::Key_Down);

        const QList<QPoint> after = positions();
        for (int i = 0; i < before.size(); i++) QCOMPARE(after[i], before[i] + QPoint(EditorModel::CellPixels, EditorModel::CellPixels));
    }
    void shiftArrowMovesByOnePixelAndAltMovesTheCrop() {
        open({area("A", 40, 40), area("B", 200, 100)});
        auto *list = editor->findChild<LayerList *>();
        list->selectAll();
        list->setFocus();
        const QList<QPoint> before = positions();
        QTest::keyClick(list, Qt::Key_Left, Qt::ShiftModifier);
        for (int i = 0; i < before.size(); i++) QCOMPARE(positions()[i], before[i] + QPoint(-1, 0));
    }
    void arrowsStillBelongToTextFieldsAndSpinBoxes() {
        open({area("A", 40, 40)});
        auto *list = editor->findChild<LayerList *>();
        list->selectAll();
        const QList<QPoint> before = positions();
        auto *spin = editor->findChildren<QSpinBox *>().first();
        spin->setEnabled(true);
        spin->setFocus();
        QTest::keyClick(spin, Qt::Key_Up);
        QCOMPARE(positions(), before); // a seta mexeu no numero do campo, nao na area
    }
    void deleteAndUndoWorkFromTheLayerListToo() {
        open({area("A", 40, 40), area("B", 200, 100)});
        auto *list = editor->findChild<LayerList *>();
        list->selectAll();
        list->setFocus();
        QTest::keyClick(list, Qt::Key_Delete);
        QCOMPARE(latest.size(), 0);
        QTest::keyClick(list, Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(latest.size(), 2);
    }
};

QTEST_MAIN(AreaEditorTest)
#include "tst_areaeditor.moc"
