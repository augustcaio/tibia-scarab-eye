#pragma once
#include "RegionSpec.h"
#include <QImage>
#include <QWidget>

class QPainter;

// Uma area recortada do jogo, mostrada por cima da tela. Substitui o Overlay.cs: no lugar de uma miniatura do DWM, desenha o
// recorte do quadro capturado; no lugar de WS_EX_TOPMOST/TRANSPARENT/NOACTIVATE, e uma superficie layer-shell (camada overlay,
// sem foco, o mouse atravessa) posicionada em pixels da tela.
class Overlay : public QWidget {
    Q_OBJECT
public:
    static constexpr int Border = 3;

    explicit Overlay(const RegionSpec &spec, QWidget *parent = nullptr);
    const RegionSpec &spec() const { return spec_; }
    void setSpec(const RegionSpec &spec);
    void setFrame(const QImage &frame);
    // Desenha a overlay em r sobre o que ja houver em p: resultado = opacidade*overlay + (1-opacidade)*fundo.
    static void paint(QPainter &p, const QRect &r, const QImage &frame, const RegionSpec &spec);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    void applyGeometry();

    RegionSpec spec_;
    QImage frame_;
};
