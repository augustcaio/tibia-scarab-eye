// Porte dos testes de mouse/teclado de AreaEditorTests.cs: eventos reais sobre a previa do editor (plataforma offscreen).
#include "EditorCanvas.h"
#include <QApplication>
#include <QtTest>

namespace {
const QSize Source(640, 480);
const QPoint Origin(300, 200);
RegionSpec area(const QString &name, int x, int y) {
    RegionSpec s;
    s.name = name; s.x = .1; s.y = .1; s.w = .2; s.h = .1;
    s.left = Origin.x() + x; s.top = Origin.y() + y; s.width = 120; s.height = 40; s.opacity = 100;
    return s;
}
}

class EditorCanvasTest : public QObject {
    Q_OBJECT
    std::unique_ptr<EditorModel> model;
    std::unique_ptr<EditorCanvas> canvas;

    void open(const QList<RegionSpec> &areas = {}) {
        model = std::make_unique<EditorModel>(areas, Source, Origin);
        canvas = std::make_unique<EditorCanvas>(model.get());
        QImage frame(Source, QImage::Format_RGB32);
        frame.fill(QColor(60, 90, 60));
        canvas->resize(900, 700);
        canvas->show();
        canvas->setFrame(frame);
        QVERIFY(QTest::qWaitForWindowExposed(canvas.get()));
    }
    // Ponto da tela do widget sobre o pixel (x, y) do jogo, respeitando zoom e deslocamento atuais.
    QPoint pointOf(int x, int y) const {
        const QRect p = canvas->previewRect(), v = canvas->viewport();
        const double scale = double(p.width()) / v.width();
        return QPoint(p.x() + int(std::nearbyint((x - v.x()) * scale)), p.y() + int(std::nearbyint((y - v.y()) * scale)));
    }
    void drag(Qt::MouseButton button, QPoint from, QPoint to, Qt::KeyboardModifiers mods = {}) {
        QTest::mousePress(canvas.get(), button, mods, from);
        QTest::mouseMove(canvas.get(), (from + to) / 2);
        QTest::mouseMove(canvas.get(), to);
        QTest::mouseRelease(canvas.get(), button, mods, to);
    }

private slots:
    void dragOnEmptySpaceCreatesASlotBlockArea() {
        open();
        drag(Qt::LeftButton, pointOf(100, 100), pointOf(250, 160));
        QCOMPARE(model->areas().size(), 1);
        const QRect crop = model->cropOf(model->areas()[0]);
        QVERIFY((crop.width() - 34) % 36 == 0 && (crop.height() - 34) % 36 == 0);
        QVERIFY(crop.width() > crop.height());
        QVERIFY(std::abs(crop.x() - 100) <= 1 && std::abs(crop.y() - 100) <= 1);
    }
    void clickWithoutDragCreatesNothing() {
        open();
        QTest::mouseClick(canvas.get(), Qt::LeftButton, {}, pointOf(200, 200));
        QCOMPARE(model->areas().size(), 0);
    }
    void squareModeCreatesASquare() {
        open();
        canvas->setSquareOnly(true);
        drag(Qt::LeftButton, pointOf(100, 100), pointOf(300, 140));
        QCOMPARE(model->areas().size(), 1);
        const QRect crop = model->cropOf(model->areas()[0]);
        QCOMPARE(crop.width(), crop.height());
    }
    void slotSnapOffCreatesTheExactRectangle() {
        open();
        canvas->setSlotSnap(false);
        const QPoint a = pointOf(120, 90), b = pointOf(260, 130);
        const QPoint sa = canvas->toSource(a), sb = canvas->toSource(b);
        drag(Qt::LeftButton, a, b);
        QCOMPARE(model->cropOf(model->areas()[0]), QRect(sa, QSize(sb.x() - sa.x(), sb.y() - sa.y())));
    }
    void draggingAnAreaMovesItSnappedToTheCell() {
        open({area("A", 100, 100)});
        const QRect before = model->rectOf(model->areas()[0]);
        drag(Qt::LeftButton, pointOf(before.x() + 20, before.y() + 10), pointOf(before.x() + 20 + 77, before.y() + 10 + 53));
        const QRect after = model->rectOf(model->areas()[0]);
        QVERIFY(after.topLeft() != before.topLeft());
        QCOMPARE(after.x() % EditorModel::CellPixels, 0);
        QCOMPARE(after.y() % EditorModel::CellPixels, 0);
        QVERIFY(model->canUndo());
    }
    void arrowsMoveAndDeleteRemoves() {
        open({area("A", 100, 100)});
        model->setSelection({model->areas()[0].obsId});
        canvas->setFocus();
        const QPoint p = model->rectOf(model->areas()[0]).topLeft();
        QTest::keyClick(canvas.get(), Qt::Key_Right);
        QCOMPARE(model->rectOf(model->areas()[0]).topLeft(), p + QPoint(EditorModel::CellPixels, 0));
        QTest::keyClick(canvas.get(), Qt::Key_Down, Qt::ShiftModifier);
        QCOMPARE(model->rectOf(model->areas()[0]).topLeft(), p + QPoint(EditorModel::CellPixels, 1));
        QTest::keyClick(canvas.get(), Qt::Key_Delete);
        QCOMPARE(model->areas().size(), 0);
        QTest::keyClick(canvas.get(), Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(model->areas().size(), 1);
    }
    void shiftDragOnEmptySpaceSelectsTheAreasInsideTheRectangle() {
        open({area("A", 50, 50), area("B", 400, 300)});
        drag(Qt::LeftButton, pointOf(20, 20), pointOf(250, 160), Qt::ShiftModifier);
        QCOMPARE(model->selection().size(), 1);
        QCOMPARE(model->selection()[0], model->areas()[0].obsId);
        QCOMPARE(model->areas().size(), 2); // nada foi criado
    }
    void wheelZoomsAroundThePointer() {
        open();
        const QPoint at = pointOf(320, 240);
        QWheelEvent up(at, canvas->mapToGlobal(at), QPoint(), QPoint(0, 120), Qt::NoButton, {}, Qt::NoScrollPhase, false);
        QApplication::sendEvent(canvas.get(), &up);
        QCOMPARE(canvas->zoomIndex(), 1);
        QCOMPARE(canvas->viewport().width(), Source.width() / 2);
        QVERIFY(canvas->viewport().contains(QPoint(320, 240)));
        QWheelEvent down(at, canvas->mapToGlobal(at), QPoint(), QPoint(0, -120), Qt::NoButton, {}, Qt::NoScrollPhase, false);
        QApplication::sendEvent(canvas.get(), &down);
        QCOMPARE(canvas->zoomIndex(), 0);
    }
    void middleAndRightButtonsPanInsteadOfCreating() {
        open();
        canvas->setZoomIndex(2);
        const QPoint vp = canvas->viewport().topLeft();
        for (Qt::MouseButton b : {Qt::MiddleButton, Qt::RightButton}) {
            const QPoint before = canvas->viewport().topLeft();
            const QPoint c = canvas->previewRect().center();
            drag(b, c, c - QPoint(40, 30));
            QVERIFY(canvas->viewport().topLeft() != before);
        }
        Q_UNUSED(vp);
        QCOMPARE(model->areas().size(), 0);
    }
    void holdingSpacePansInsteadOfCreating() {
        open();
        canvas->setZoomIndex(2);
        canvas->setFocus();
        const QPoint before = canvas->viewport().topLeft();
        QTest::keyPress(canvas.get(), Qt::Key_Space);
        const QPoint c = canvas->previewRect().center();
        drag(Qt::LeftButton, c, c - QPoint(40, 30));
        QTest::keyRelease(canvas.get(), Qt::Key_Space);
        QVERIFY(canvas->viewport().topLeft() != before);
        QCOMPARE(model->areas().size(), 0);
    }
    void arrowsMoveEveryAreaOfAMarqueeSelection() {
        open({area("A", 50, 50), area("B", 200, 100), area("C", 500, 400)});
        drag(Qt::LeftButton, pointOf(20, 20), pointOf(380, 220), Qt::ShiftModifier); // pega A e B, nao C
        QCOMPARE(model->selection().size(), 2);
        const QPoint a = model->rectOf(model->areas()[0]).topLeft(), b = model->rectOf(model->areas()[1]).topLeft(), c = model->rectOf(model->areas()[2]).topLeft();
        QTest::keyClick(canvas.get(), Qt::Key_Right);
        QTest::keyClick(canvas.get(), Qt::Key_Down);
        QCOMPARE(model->rectOf(model->areas()[0]).topLeft(), a + QPoint(8, 8));
        QCOMPARE(model->rectOf(model->areas()[1]).topLeft(), b + QPoint(8, 8));
        QCOMPARE(model->rectOf(model->areas()[2]).topLeft(), c); // a fora da selecao nao anda
    }
    void ctrlClickTogglesAnAreaInTheSelection() {
        open({area("A", 50, 50), area("B", 400, 300)});
        const QRect a = model->rectOf(model->areas()[0]), b = model->rectOf(model->areas()[1]);
        QTest::mouseClick(canvas.get(), Qt::LeftButton, {}, pointOf(a.center().x(), a.center().y()));
        QTest::mouseClick(canvas.get(), Qt::LeftButton, Qt::ControlModifier, pointOf(b.center().x(), b.center().y()));
        QCOMPARE(model->selection().size(), 2);
        QTest::mouseClick(canvas.get(), Qt::LeftButton, Qt::ControlModifier, pointOf(b.center().x(), b.center().y()));
        QCOMPARE(model->selection().size(), 1);
    }
};

QTEST_MAIN(EditorCanvasTest)
#include "tst_editorcanvas.moc"
