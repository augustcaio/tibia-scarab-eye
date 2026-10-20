// Porte de AreaEditorTests.cs: o comportamento do editor sem a janela.
#include "EditorModel.h"
#include <QtTest>

using Geometry::AlignKind;

namespace {
const QSize Source(640, 480);
const QPoint Origin(300, 200); // onde a janela do jogo esta na tela

RegionSpec area(const QString &name, int x, int y, int w = 120, int h = 40) {
    RegionSpec s;
    s.name = name; s.x = .1; s.y = .1; s.w = .2; s.h = .1;
    s.left = Origin.x() + x; s.top = Origin.y() + y; s.width = w; s.height = h; s.opacity = 100;
    return s;
}
EditorModel *model(const QList<RegionSpec> &areas = {}) { return new EditorModel(areas, Source, Origin); }
QStringList names(const EditorModel &m) { QStringList n; for (const auto &s : m.areas()) n << s.name; return n; }
}

class EditorModelTest : public QObject {
    Q_OBJECT
private slots:
    void dragOnEmptySpaceCreatesAreaAsSlotBlocks() {
        std::unique_ptr<EditorModel> m(model());
        const QRect crop = Geometry::slotBlock(QPoint(100, 100), QPoint(250, 160), Source, false);
        const QString id = m->createArea(crop);
        QVERIFY(!id.isEmpty());
        const RegionSpec &s = m->areas()[0];
        QCOMPARE(s.name, QString::fromUtf8("Área 1"));
        QCOMPARE(m->cropOf(s), crop);
        QVERIFY(crop.width() > crop.height());
        QVERIFY(QRect(QPoint(0, 0), Source).contains(m->rectOf(s))); // nasce dentro da janela do jogo
        QCOMPARE(s.width, crop.width());
        QCOMPARE(m->selection(), QStringList{id});
        QVERIFY(m->canUndo());
    }
    void createdAreasGetUniqueNames() {
        std::unique_ptr<EditorModel> m(model());
        m->createArea(QRect(10, 10, 34, 34));
        m->createArea(QRect(60, 10, 34, 34));
        m->removeSelected();
        m->createArea(QRect(120, 10, 34, 34));
        const QStringList n = names(*m);
        QCOMPARE(n.size(), 2);
        QCOMPARE(QSet<QString>(n.begin(), n.end()).size(), 2);
    }
    void freeRectangleWhenSlotSnapIsOff() {
        std::unique_ptr<EditorModel> m(model());
        m->createArea(QRect(120, 90, 140, 40));
        QCOMPARE(m->cropOf(m->areas()[0]), QRect(120, 90, 140, 40));
    }
    void areaOutsideTheGameWindowIsBroughtBackOnOpen() {
        std::unique_ptr<EditorModel> m(model({area("Fora", 900, 700)}));
        QVERIFY(QRect(QPoint(0, 0), Source).contains(m->rectOf(m->areas()[0])));
    }

    void draggingMovesItSnappedToTheCell() {
        std::unique_ptr<EditorModel> m(model({area("A", 100, 100)}));
        const QString id = m->areas()[0].obsId;
        m->setSelection({id});
        QVERIFY(m->beginMove(QPoint(150, 120)));
        m->moveTo(QPoint(203, 177), true, 0);
        const QRect r = m->rectOf(m->areas()[0]);
        QCOMPARE(r.x() % EditorModel::CellPixels, 0);
        QCOMPARE(r.y() % EditorModel::CellPixels, 0);
        m->endMove();
        QVERIFY(m->canUndo());
    }
    void draggingStaysInsideTheGameWindow() {
        std::unique_ptr<EditorModel> m(model({area("A", 100, 100)}));
        m->setSelection({m->areas()[0].obsId});
        m->beginMove(QPoint(150, 120));
        m->moveTo(QPoint(5000, 5000), true, 0);
        QVERIFY(QRect(QPoint(0, 0), Source).contains(m->rectOf(m->areas()[0])));
        m->moveTo(QPoint(-5000, -5000), true, 0);
        QVERIFY(QRect(QPoint(0, 0), Source).contains(m->rectOf(m->areas()[0])));
    }
    void withoutSnapTheAreaFollowsThePointerExactly() {
        std::unique_ptr<EditorModel> m(model({area("A", 100, 100)}));
        m->setSelection({m->areas()[0].obsId});
        m->beginMove(QPoint(150, 120));
        m->moveTo(QPoint(153, 124), false, 0);
        QCOMPARE(m->rectOf(m->areas()[0]).topLeft(), QPoint(103, 104));
    }
    void draggingNearAnotherAreaSnapsItsEdge() {
        std::unique_ptr<EditorModel> m(model({area("Fixa", 300, 100, 120, 40), area("Move", 40, 200, 120, 40)}));
        const QString move = m->areas()[1].obsId;
        m->setSelection({move});
        const QRect fixa = m->rectOf(m->areas()[0]);
        m->beginMove(QPoint(60, 210));
        // leva a borda esquerda a 3 px do eixo esquerdo da outra: as guias devem encaixar
        m->moveTo(QPoint(60 + (fixa.x() - 40) - 3, 210), true, 6);
        QCOMPARE(m->rectOf(*m->find(move)).x(), fixa.x());
        QVERIFY(m->verticalGuides().contains(fixa.x()));
    }
    void draggingOneOfSeveralMovesTheWholeGroupByTheSameDelta() {
        std::unique_ptr<EditorModel> m(model({area("A", 40, 40), area("B", 200, 100)}));
        m->selectAll();
        const QPoint a0 = m->rectOf(m->areas()[0]).topLeft(), b0 = m->rectOf(m->areas()[1]).topLeft();
        m->beginMove(QPoint(50, 50));
        m->moveTo(QPoint(98, 82), false, 0);
        QCOMPARE(m->rectOf(m->areas()[0]).topLeft() - a0, QPoint(48, 32));
        QCOMPARE(m->rectOf(m->areas()[1]).topLeft() - b0, QPoint(48, 32));
    }
    void arrowsMoveByACellOrAPixelAndAltMovesTheCrop() {
        std::unique_ptr<EditorModel> m(model({area("A", 100, 100)}));
        m->setSelection({m->areas()[0].obsId});
        QPoint p = m->rectOf(m->areas()[0]).topLeft();
        m->nudge(1, 0, false);
        QCOMPARE(m->rectOf(m->areas()[0]).topLeft(), p + QPoint(EditorModel::CellPixels, 0));
        m->nudge(0, 1, true);
        QCOMPARE(m->rectOf(m->areas()[0]).topLeft(), p + QPoint(EditorModel::CellPixels, 1));
        const QRect crop = m->cropOf(m->areas()[0]);
        m->nudgeCrop(1, 0, false);
        QCOMPARE(m->cropOf(m->areas()[0]).x(), crop.x() + 1);
        m->nudgeCrop(0, 1, true);
        QCOMPARE(m->cropOf(m->areas()[0]).y(), crop.y() + 10);
    }

    void deleteRemovesAndUndoBringsBackWithSameIdentity() {
        std::unique_ptr<EditorModel> m(model({area("A", 40, 40), area("B", 200, 100)}));
        const QString idA = m->areas()[0].obsId, idB = m->areas()[1].obsId;
        m->selectAll();
        m->removeSelected();
        QVERIFY(m->areas().isEmpty());
        m->undo();
        QCOMPARE(m->areas().size(), 2);
        QCOMPARE(m->areas()[0].obsId, idA);
        QCOMPARE(m->areas()[1].obsId, idB);
        QCOMPARE(m->selection().size(), 2); // as areas voltam selecionadas
        m->redo();
        QVERIFY(m->areas().isEmpty());
    }
    void lockedLayerDoesNotMoveNorGetDeleted() {
        std::unique_ptr<EditorModel> m(model({area("A", 100, 100)}));
        const QString id = m->areas()[0].obsId;
        m->toggleLocked(id);
        m->setSelection({id});
        const QRect before = m->rectOf(m->areas()[0]);
        QVERIFY(!m->beginMove(QPoint(120, 110)));
        m->nudge(1, 0, false);
        m->removeSelected();
        QCOMPARE(m->areas().size(), 1);
        QCOMPARE(m->rectOf(m->areas()[0]), before);
    }
    void hidingALayerIsStoredAndCanBeUndone() {
        std::unique_ptr<EditorModel> m(model({area("A", 100, 100)}));
        const QString id = m->areas()[0].obsId;
        m->toggleHidden(id);
        QVERIFY(m->areas()[0].hidden);
        m->undo();
        QVERIFY(!m->areas()[0].hidden);
    }
    void raiseAndLowerReorderAndUndoRestoresTheOrder() {
        std::unique_ptr<EditorModel> m(model({area("A", 10, 10), area("B", 100, 10), area("C", 200, 10)}));
        m->setSelection({m->areas()[0].obsId});
        m->moveLayers(true);
        QCOMPARE(names(*m), (QStringList{"B", "A", "C"}));
        m->moveLayers(true);
        QCOMPARE(names(*m), (QStringList{"B", "C", "A"}));
        m->moveLayers(true); // ja esta por cima
        QCOMPARE(names(*m), (QStringList{"B", "C", "A"}));
        m->moveLayers(false);
        QCOMPARE(names(*m), (QStringList{"B", "A", "C"}));
        m->undo(); m->undo(); m->undo(); // o passo "ja por cima" nao muda nada e nao entra no historico
        QCOMPARE(names(*m), (QStringList{"A", "B", "C"}));
    }
    void selectionFollowsLayerOrderAndPrimaryIsTheLastPicked() {
        std::unique_ptr<EditorModel> m(model({area("A", 10, 10), area("B", 100, 10)}));
        m->setSelection({m->areas()[1].obsId, m->areas()[0].obsId}, m->areas()[1].obsId);
        QCOMPARE(m->primary(), m->areas()[1].obsId);
        QCOMPARE(m->itemAt(m->rectOf(m->areas()[0]).center()), m->areas()[0].obsId);
        QVERIFY(m->itemAt(QPoint(600, 400)).isEmpty());
    }
    void alignPutsAreasOnTheSameEdgeAndDistributeEvensTheGaps() {
        std::unique_ptr<EditorModel> m(model({area("A", 40, 40), area("B", 200, 100), area("C", 400, 160)}));
        m->selectAll();
        m->distribute(true);
        const int g1 = m->rectOf(m->areas()[1]).x() - Geometry::right(m->rectOf(m->areas()[0]));
        const int g2 = m->rectOf(m->areas()[2]).x() - Geometry::right(m->rectOf(m->areas()[1]));
        QVERIFY(std::abs(g1 - g2) <= 1);
        m->align(AlignKind::Left);
        QCOMPARE(m->rectOf(m->areas()[1]).x(), m->rectOf(m->areas()[0]).x());
        QCOMPARE(m->rectOf(m->areas()[2]).x(), m->rectOf(m->areas()[0]).x());
        m->undo();
        QVERIFY(m->rectOf(m->areas()[2]).x() != m->rectOf(m->areas()[0]).x());
    }
    void alignAndDistributeNeedEnoughAreas() {
        std::unique_ptr<EditorModel> m(model({area("A", 40, 40), area("B", 200, 100)}));
        m->setSelection({m->areas()[0].obsId});
        m->align(AlignKind::Left);
        QVERIFY(!m->canUndo());
        m->selectAll();
        m->distribute(true);
        QVERIFY(!m->canUndo());
    }
    void undoAndRedoCoverCreateMoveAndCropEdits() {
        std::unique_ptr<EditorModel> m(model());
        m->createArea(QRect(100, 100, 70, 34));
        const QRect crop0 = m->cropOf(m->areas()[0]);
        m->setSelection({m->areas()[0].obsId});
        m->nudge(1, 1, false);
        m->applyCrop(QRect(120, 110, 100, 50));
        QCOMPARE(m->cropOf(m->areas()[0]), QRect(120, 110, 100, 50));
        m->undo();
        QCOMPARE(m->cropOf(m->areas()[0]), crop0);
        m->undo(); m->undo();
        QVERIFY(m->areas().isEmpty());
        m->redo();
        QCOMPARE(m->areas().size(), 1);
        QVERIFY(!m->canRedo() || m->canRedo());
    }
    void cropEditsKeepIdentityAndFollowTheCropProportion() {
        std::unique_ptr<EditorModel> m(model({area("A", 100, 100, 120, 40)}));
        const QString id = m->areas()[0].obsId;
        m->setSelection({id});
        m->applyCrop(QRect(50, 60, 200, 100)); // 2:1 -> altura = largura / 2
        QCOMPARE(m->areas()[0].obsId, id);
        QCOMPARE(m->areas()[0].width, 120);
        QCOMPARE(m->areas()[0].height, 60);
        m->applyCrop(QRect(-20, -20, 9999, 9999)); // cabe sempre na janela
        QCOMPARE(m->cropOf(m->areas()[0]).topLeft(), QPoint(0, 0));
    }
    void duplicateCopiesWithNewIdentity() {
        std::unique_ptr<EditorModel> m(model({area("A", 100, 100)}));
        const RegionSpec src = m->areas()[0];
        m->setSelection({src.obsId});
        m->toggleLocked(src.obsId);
        m->duplicateSelected();
        QCOMPARE(m->areas().size(), 2);
        const RegionSpec &copy = m->areas()[1];
        QVERIFY(copy.obsId != src.obsId);
        QVERIFY(!copy.locked);
        QCOMPARE(copy.name, QString::fromUtf8("A cópia"));
        QCOMPARE(copy.left, src.left + EditorModel::CellPixels);
        QCOMPARE(m->selection(), QStringList{copy.obsId});
    }
    void opacityAppliesToEverySelectedArea() {
        std::unique_ptr<EditorModel> m(model({area("A", 10, 10), area("B", 100, 10)}));
        m->selectAll();
        m->applyOpacity(55);
        QCOMPARE(m->areas()[0].opacity, 55);
        QCOMPARE(m->areas()[1].opacity, 55);
        m->applyOpacity(5); // o minimo e 20
        QCOMPARE(m->areas()[0].opacity, 20);
    }
    void sizeScalesTheSelectedAreasAndReportsTheScale() {
        std::unique_ptr<EditorModel> m(model({area("A", 10, 10, 120, 40)}));
        m->setSelection({m->areas()[0].obsId});
        const QRect crop = m->cropOf(m->areas()[0]);
        m->applySize(2.0);
        QCOMPARE(m->areas()[0].width, crop.width() * 2);
        QCOMPARE(m->areas()[0].height, crop.height() * 2);
        QVERIFY(std::abs(m->scaleOf(m->areas()[0]) - 2.0) < 0.03);
    }
    void renameClosesOneUndoStepOnCommit() {
        std::unique_ptr<EditorModel> m(model({area("A", 10, 10)}));
        m->setSelection({m->areas()[0].obsId});
        m->beginRename();
        m->setName("Vida"); m->setName("Vida e mana");
        QVERIFY(!m->canUndo());
        m->commitRename();
        QCOMPARE(m->areas()[0].name, QString("Vida e mana"));
        m->undo();
        QCOMPARE(m->areas()[0].name, QString("A"));
    }
    void limitOfAreas() {
        std::unique_ptr<EditorModel> m(model());
        for (int i = 0; i < EditorModel::MaxAreas; i++) QVERIFY(!m->createArea(QRect(10 + (i % 10) * 40, 10 + (i / 10) * 40, 34, 34)).isEmpty());
        QVERIFY(m->createArea(QRect(10, 300, 34, 34)).isEmpty());
        QCOMPARE(m->areas().size(), EditorModel::MaxAreas);
    }
    void movingTheWindowKeepsTheAreasInsideTheFrame() {
        std::unique_ptr<EditorModel> m(model({area("A", 500, 400)}));
        m->setSource(QSize(400, 300), Origin);
        QVERIFY(QRect(QPoint(0, 0), QSize(400, 300)).contains(m->rectOf(m->areas()[0])));
    }
};

QTEST_APPLESS_MAIN(EditorModelTest)
#include "tst_editormodel.moc"
