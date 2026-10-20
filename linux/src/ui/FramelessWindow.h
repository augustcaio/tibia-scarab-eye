#pragma once
#include "StoneWidgets.h"
#include <QWidget>

// Janela sem a moldura do sistema (porte de FramelessForm.cs). O corpo e um retangulo com a borda dourada; o cabecalho tem o
// titulo e o texto pequeno a esquerda e os botoes de minimizar e fechar a direita. Mover e redimensionar usam o compositor
// (startSystemMove/startSystemResize), pois no Wayland a janela nao se posiciona sozinha.
class FramelessWindow : public QWidget {
    Q_OBJECT
public:
    // Valores logicos (96 dpi): Edge e a espessura da borda dourada e tambem a faixa que redimensiona; Gutter e o respiro entre
    // a borda e o conteudo.
    static constexpr int Edge = 8, Gutter = 24, HeaderTop = Edge + 14, ContentTop = HeaderTop + 62, CaptionButtonWidth = 30, CaptionButtonHeight = 22;

    explicit FramelessWindow(QWidget *parent = nullptr);

protected:
    void setBand(const QString &title, const QString &caption) { bandTitle_ = title; bandCaption_ = caption; update(); }
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseDoubleClickEvent(QMouseEvent *) override {} // sem barra de titulo nativa nao ha o que maximizar

private:
    Qt::Edges edgesAt(QPoint p) const;
    CaptionButton *minimize_, *close_;
    QString bandTitle_, bandCaption_;
};
