// Spike da Fase 0: overlay via wlr-layer-shell, posicionado em pixels, sem foco e transparente ao clique.
// Uso: spike_overlay X Y W H   (coordenadas da tela, origem no canto superior esquerdo)
#include <LayerShellQt/Window>
#include <QApplication>
#include <QPainter>
#include <QTimer>
#include <QWidget>

class Overlay : public QWidget {
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), QColor(40, 200, 90, 160));
        p.setPen(QPen(Qt::white, 3));
        p.drawRect(rect().adjusted(1, 1, -2, -2));
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("overlay %1x%2").arg(width()).arg(height()));
    }
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    const QStringList a = app.arguments();
    int x = a.value(1, "100").toInt(), y = a.value(2, "100").toInt();
    int w = a.value(3, "300").toInt(), h = a.value(4, "200").toInt();

    Overlay o;
    o.setAttribute(Qt::WA_TranslucentBackground);
    o.setWindowFlags(Qt::FramelessWindowHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);
    o.resize(w, h);
    o.winId(); // cria a janela nativa antes de configurar a layer
    if (auto *ls = LayerShellQt::Window::get(o.windowHandle())) {
        ls->setLayer(LayerShellQt::Window::LayerOverlay);
        ls->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorLeft));
        ls->setMargins(QMargins(x, y, 0, 0));
        ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        ls->setExclusiveZone(-1);
        ls->setScope(QStringLiteral("tibia-scarab-eye"));
    } else {
        qWarning("layer-shell indisponivel nesta sessao");
    }
    o.show();
    QTimer::singleShot(15000, &app, &QCoreApplication::quit);
    return app.exec();
}
