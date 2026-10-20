#pragma once
#include "EditorModel.h"
#include <QImage>
#include <QWidget>

// A previa do editor: mostra o jogo ao vivo (o quadro capturado), as areas recortadas e os contornos. Cuida de zoom, mover a
// visao, desenhar uma area nova, mover areas e o retangulo de selecao. Porte da parte visual de AreaEditor.cs + EditorAdorner.cs;
// no Windows as guias eram uma janela a parte por cima da miniatura do DWM, aqui tudo e pintado no mesmo widget.
class EditorCanvas : public QWidget {
    Q_OBJECT
public:
    static constexpr int GuidePixels = 6;
    static constexpr double ZoomLevels[4] = {1, 2, 4, 8};

    explicit EditorCanvas(EditorModel *model, QWidget *parent = nullptr);
    void setFrame(const QImage &frame);
    void setSlotSnap(bool on) { slotSnap_ = on; }
    void setSquareOnly(bool on) { squareOnly_ = on; }
    void setZoomIndex(int index, QPoint anchorInWidget = QPoint(-1, -1));
    int zoomIndex() const { return zoomIndex_; }
    // Mapeamentos (publicos para os testes)
    QRect previewRect() const { return preview_; }
    QRect viewport() const { return viewport_; }
    QPoint toSource(QPoint widgetPoint) const;
    QRect toView(const QRect &sourceRect) const;

    // O teclado do editor (setas, Delete, Ctrl+Z/Y/A/D, Espaco). A janela do editor chama isto para qualquer controle com o foco,
    // como o ProcessCmdKey do app Windows; devolve true se a tecla foi tratada.
    bool handleKeyPress(QKeyEvent *e);
    bool handleKeyRelease(QKeyEvent *e);

signals:
    void zoomIndexChanged(int index);
    void pixelHovered(QPoint sourcePixel, bool inside);

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void wheelEvent(QWheelEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
    void keyReleaseEvent(QKeyEvent *) override;
    void leaveEvent(QEvent *) override;
    void focusOutEvent(QFocusEvent *) override;

private:
    enum class Gesture { None, Pan, Move, Draw, Marquee };
    double viewScale() const { return preview_.width() > 0 && viewport_.width() > 0 ? double(preview_.width()) / viewport_.width() : 1; }
    void updateView();
    void updateCursor(QPoint p);
    void begin(QMouseEvent *e);
    void continueGesture(QPoint p);
    void end(QMouseEvent *e);
    void drawItem(QPainter &p, const RegionSpec &s);

    EditorModel *model_;
    QImage frame_;
    QRect viewport_, preview_, drawing_, marquee_;
    int zoomIndex_ = 0;
    Gesture gesture_ = Gesture::None;
    Qt::MouseButton panButton_ = Qt::NoButton;
    QPoint panStart_, panOrigin_, drawAnchor_, marqueeAnchor_;
    QStringList marqueeBase_;
    bool spaceDown_ = false, slotSnap_ = true, squareOnly_ = false;
};
