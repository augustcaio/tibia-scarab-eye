#include "Theme.h"
#include <QApplication>
#include <QPalette>
#include <QPixmap>
#include <QRandomGenerator>

QColor Theme::mixed(const QColor &c, const QColor &with, double a) {
    return QColor(int(c.red() + (with.red() - c.red()) * a), int(c.green() + (with.green() - c.green()) * a), int(c.blue() + (with.blue() - c.blue()) * a));
}

QFont Theme::font(double points, bool bold) {
    QFont f("Tahoma");
    f.setStyleHint(QFont::SansSerif);
    f.setPointSizeF(points);
    f.setBold(bold);
    return f;
}

void Theme::stoneFrame(QPainter &p, QRect r) {
    if (r.width() < 6 || r.height() < 6) return;
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);
    const int l = r.left(), t = r.top(), rt = r.left() + r.width() - 1, b = r.top() + r.height() - 1;
    p.setPen(BevelLight); p.drawLine(l, t, rt, t); p.drawLine(l, t, l, b);
    p.setPen(BevelDark); p.drawLine(l, b, rt, b); p.drawLine(rt, t, rt, b);
    p.setBrush(Qt::NoBrush);
    p.setPen(BevelMiddle); p.drawRect(QRect(l + 1, t + 1, r.width() - 3, r.height() - 3));
    p.setPen(BevelDark); p.drawRect(QRect(l + 2, t + 2, r.width() - 5, r.height() - 5));
    p.restore();
}

void Theme::goldFrame(QPainter &p, const QRect &r, int ring) {
    // Cores amostradas dos arabescos dourados do logo: claro, medio, sombra e contorno escuro.
    const QColor light(235, 192, 98), mid(198, 122, 37), shade(145, 63, 18), line(66, 30, 8);
    const QColor lit[4] = {line, light, mid, line}, shaded[4] = {line, mid, shade, line};
    for (int i = 0; i < 4; i++) {
        const QRect o(r.x() + i * ring, r.y() + i * ring, r.width() - 2 * i * ring, r.height() - 2 * i * ring);
        if (o.width() <= 2 * ring || o.height() <= 2 * ring) break;
        p.fillRect(o.x(), o.y(), o.width(), ring, lit[i]);
        p.fillRect(o.x(), o.y(), ring, o.height(), lit[i]);
        p.fillRect(o.x(), o.y() + o.height() - ring, o.width(), ring, shaded[i]);
        p.fillRect(o.x() + o.width() - ring, o.y(), ring, o.height(), shaded[i]);
    }
}

QPixmap Theme::stone() {
    // Mesma textura do app Windows: tom base 53 com ruido de +-5 e um brilho a cada 13 pixels na diagonal; semente fixa.
    QImage image(96, 96, QImage::Format_RGB32);
    QRandomGenerator random(71);
    for (int y = 0; y < 96; y++)
        for (int x = 0; x < 96; x++) {
            const int shade = 53 + int(random.bounded(11)) - 5 + ((x + y) % 13 == 0 ? 3 : 0);
            image.setPixel(x, y, qRgb(shade, shade, shade - 2));
        }
    return QPixmap::fromImage(image);
}

QString Theme::styleSheet() {
    return QString(R"(
QWidget { color: #e6e6dc; }
QLabel { background: transparent; }
QLabel[muted="true"] { color: #c0c0b5; }
QLabel[caption="true"] { color: #e6e6dc; }
QComboBox, QSpinBox, QLineEdit {
    background: #272725; color: #e6e6dc; padding: 3px 6px; min-height: 20px; selection-background-color: #5c523a;
    border: 1px solid; border-top-color: #161615; border-left-color: #161615; border-bottom-color: #85857e; border-right-color: #85857e;
}
QComboBox:disabled, QSpinBox:disabled, QLineEdit:disabled { color: #8c8c82; }
QComboBox QAbstractItemView { background: #272725; color: #e6e6dc; selection-background-color: #454542; border: 1px solid #161615; }
QComboBox::drop-down { border: none; width: 20px; }
QComboBox#presets { background: white; color: #101010; border: 1px solid #1a1a1a; padding: 1px 6px; }
QComboBox#presets::down-arrow { image: url(:/arrow-down.svg); width: 10px; height: 6px; }
QComboBox#presets:disabled { background: #d8d8d8; color: #707070; }
QComboBox#presets QAbstractItemView { background: #272725; color: #e6e6dc; selection-background-color: #454542; }
QListWidget { background: #272725; border: 1px solid; border-top-color: #161615; border-left-color: #161615; border-bottom-color: #85857e; border-right-color: #85857e; }
QCheckBox { spacing: 8px; background: transparent; }
QCheckBox::indicator { width: 14px; height: 14px; background: #272725; border: 1px solid #85857e; }
QCheckBox::indicator:checked { background: #d7cfad; border: 1px solid #161615; }
QMenu { background: #272725; color: #e6e6dc; border: 1px solid #85857e; }
QMenu::item { padding: 5px 22px; }
QMenu::item:selected { background: #5c523a; }
QMenu::item:disabled { color: #8c8c82; }
QMenu::separator { height: 1px; background: #4f4f4a; margin: 4px 8px; }
QToolTip { background: #272725; color: #e6e6dc; border: 1px solid #85857e; }
QMessageBox, QDialog { background: #353533; }
)");
}

void Theme::install(QApplication &app) {
    QFont::insertSubstitution("Tahoma", "DejaVu Sans Condensed");
    QFont::insertSubstitution("Tahoma", "Liberation Sans");
    app.setFont(font(9));
    app.setStyle("Fusion"); // a folha de estilo assenta melhor sobre um estilo que nao desenha por conta propria
    QPalette palette;
    palette.setBrush(QPalette::Window, QBrush(stone()));
    palette.setColor(QPalette::WindowText, Ink);
    palette.setColor(QPalette::Base, Field);
    palette.setColor(QPalette::AlternateBase, Surface);
    palette.setColor(QPalette::Text, Ink);
    palette.setColor(QPalette::Button, Surface);
    palette.setColor(QPalette::ButtonText, Ink);
    palette.setColor(QPalette::ToolTipBase, Field);
    palette.setColor(QPalette::ToolTipText, Ink);
    palette.setColor(QPalette::Highlight, QColor(92, 82, 58));
    palette.setColor(QPalette::HighlightedText, Ink);
    palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(140, 140, 130));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor(140, 140, 130));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(140, 140, 130));
    app.setPalette(palette);
    app.setStyleSheet(styleSheet());
}
