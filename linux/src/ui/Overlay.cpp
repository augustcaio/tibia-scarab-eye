#include "Overlay.h"
#include "Geometry.h"
#include "Theme.h"
#include <LayerShellQt/Window>
#include <QGuiApplication>
#include <QPainter>
#include <QScreen>

Overlay::Overlay(const RegionSpec &spec, QWidget *parent) : QWidget(parent), spec_(spec) {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus | Qt::Tool);
    setWindowTitle(QStringLiteral("Tibia Scarab Eye overlay • ") + spec.name);
    winId(); // cria a janela nativa antes de configurar a camada
    if (auto *layer = LayerShellQt::Window::get(windowHandle())) {
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorLeft));
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        layer->setExclusiveZone(-1);
        layer->setScope(QStringLiteral("tibia-scarab-eye"));
    }
    applyGeometry();
}

void Overlay::setSpec(const RegionSpec &spec) { spec_ = spec; applyGeometry(); update(); }

void Overlay::applyGeometry() {
    const QSize size(spec_.width + 2 * Border, spec_.height + 2 * Border);
    // Nunca deixa a overlay fora de um monitor conectado (como Geometry.Restore no app Windows).
    const QRect area = QGuiApplication::primaryScreen()->geometry();
    const QRect where = Geometry::restore(QRect(QPoint(spec_.left, spec_.top), size), QRect(QPoint(0, 0), area.size()));
    if (auto *layer = LayerShellQt::Window::get(windowHandle())) layer->setMargins(QMargins(where.x(), where.y(), 0, 0));
    resize(where.size());
}

void Overlay::setFrame(const QImage &frame) { frame_ = frame; update(); }

// Borda e recorte, opacos. A opacidade e aplicada depois, uma vez so (borda, fundo preto e imagem se sobrepoem).
static void drawOpaque(QPainter &p, const QRect &r, const QImage &frame, const RegionSpec &spec) {
    Theme::frame(p, r);
    const QRect content(r.x() + Overlay::Border, r.y() + Overlay::Border, std::max(1, r.width() - 2 * Overlay::Border), std::max(1, r.height() - 2 * Overlay::Border));
    p.fillRect(content, Qt::black);
    if (frame.isNull()) return;
    const QRect crop = spec.crop(frame.size());
    const QRect target = Geometry::fit(crop.size(), content);
    if (target.isNull()) return;
    p.drawImage(target, frame, crop);
}

void Overlay::paint(QPainter &p, const QRect &r, const QImage &frame, const RegionSpec &spec) {
    if (spec.opacity >= 100) return drawOpaque(p, r, frame, spec);
    const qreal dpr = p.device()->devicePixelRatioF();
    QImage layer(r.size() * dpr, QImage::Format_RGB32);
    layer.setDevicePixelRatio(dpr);
    { QPainter l(&layer); drawOpaque(l, QRect(QPoint(), r.size()), frame, spec); }
    p.setOpacity(spec.opacity / 100.0);
    p.drawImage(r.topLeft(), layer);
}

void Overlay::paintEvent(QPaintEvent *) {
    QPainter p(this);
    paint(p, rect(), frame_, spec_);
}
