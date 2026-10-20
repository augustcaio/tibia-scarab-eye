#pragma once
#include <QColor>
#include <QFont>
#include <QPainter>
#include <QRect>

class QApplication;

// Tema de pedra do Tibia Scarab Eye (porte de Theme.cs): fundo de pedra, botoes em relevo, dourado nas acoes principais.
namespace Theme {
// Cores da borda das overlays (as mesmas do script do OBS: light/middle/dark).
inline const QColor Light(0x7e, 0x85, 0x85), Middle(0x4a, 0x4f, 0x4f), Dark(0x15, 0x16, 0x16);
// Paleta da interface.
inline const QColor Background(53, 53, 51), Surface(69, 69, 66), Ink(230, 230, 220), Muted(192, 192, 181), Gold(215, 207, 173), Field(39, 39, 37);

inline void frame(QPainter &p, const QRect &r) {
    p.fillRect(r, Dark);
    p.fillRect(r.adjusted(1, 1, -1, -1), Light);
    p.fillRect(r.adjusted(2, 2, -2, -2), Middle);
}

// Cores dos controles desenhados a mao (porte de Theme.cs e dos controles de UI/): placas escuras, relevo dos botoes, lampada.
inline const QColor Plaque(39, 39, 37), PlaqueEdge(79, 79, 74), BevelLight(133, 133, 126), BevelDark(22, 22, 21), BevelMiddle(79, 79, 74), Hover(88, 88, 83);
inline const QColor LampRed(206, 70, 58), LampGreen(76, 201, 84), LampAmber(234, 170, 48);

// Relevo dos botoes: brilho em cima e a esquerda, sombra embaixo e a direita, depois um anel medio e um escuro por dentro.
void stoneFrame(QPainter &p, QRect r);
// Borda dourada biselada de 4 aneis da janela (o topo e a esquerda claros, a base e a direita escuros dao o relevo do metal).
void goldFrame(QPainter &p, const QRect &r, int ring);
// Tahoma no Windows; aqui a fonte condensada mais proxima que existir, no mesmo tamanho.
QFont font(double points = 9, bool bold = false);
QColor mixed(const QColor &c, const QColor &with, double amount);

// A textura de pedra (ladrilho de 96x96, sempre igual) e a folha de estilo; aplica a paleta ao aplicativo.
QPixmap stone();
QString styleSheet();
void install(QApplication &app);
}
