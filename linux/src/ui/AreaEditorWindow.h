#pragma once
#include "EditorCanvas.h"
#include "EditorModel.h"
#include "LayerList.h"
#include "WindowTracker.h"
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include "StoneWidgets.h"
#include <QSpinBox>
#include <QWidget>
#include <functional>

// Editor de areas: um unico lugar para criar e posicionar overlays. Mostra o jogo ao vivo; arrastar no vazio cria uma area
// (o recorte e o retangulo desenhado) e arrastar uma area ja criada move a overlay. As mudancas valem na hora: nao ha aplicar
// nem cancelar. Porte de AreaEditor.cs.
class AreaEditorWindow : public QWidget {
    Q_OBJECT
public:
    AreaEditorWindow(const QList<RegionSpec> &areas, const QImage &frame, const TibiaWindowInfo &window, QWidget *parent = nullptr);
    void setFrame(const QImage &frame);
    void setWindowInfo(const TibiaWindowInfo &window);
    ~AreaEditorWindow() override;
    const QList<RegionSpec> &areas() const { return model_->areas(); }

signals:
    void areasChanged(const QList<RegionSpec> &areas); // a cada mudanca, para salvar
    void closed();

protected:
    void closeEvent(QCloseEvent *) override;
    // As teclas do editor valem para as areas selecionadas com qualquer controle focado (menos os de digitar), como no Windows.
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void refresh();
    StoneButton *panelButton(const QString &text, const QString &tip, std::function<void()> click);

    EditorModel *model_;
    EditorCanvas *canvas_;
    LayerList *layers_;
    QComboBox *name_, *zoom_, *size_;
    QCheckBox *squareOnly_, *slotSnap_;
    QSpinBox *x_, *y_, *w_, *h_, *opacity_;
    QLabel *pixel_;
    StoneButton *undo_, *redo_, *up_, *down_, *duplicate_, *remove_, *distH_, *distV_;
    StoneButton *align_[6];
    QPoint lastOrigin_;
    bool binding_ = false;
};
