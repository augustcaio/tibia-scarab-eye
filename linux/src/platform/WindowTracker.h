#pragma once
#include <QObject>
#include <QRect>
#include <QString>

// A janela do cliente do Tibia como o compositor a ve. Equivale a TibiaWindow + GetWindowRect/IsIconic do app Windows.
struct TibiaWindowInfo {
    bool found = false;
    QString title, character;
    QRect frame;  // com a decoracao (a mesma imagem que a captura entrega)
    QRect client; // so a area do jogo (coordenadas de tela)
    bool minimized = false, fullscreen = false, active = false;

    bool operator==(const TibiaWindowInfo &o) const {
        return found == o.found && title == o.title && frame == o.frame && client == o.client && minimized == o.minimized && fullscreen == o.fullscreen && active == o.active;
    }
};

// Interface: no KDE e um script do KWin; em outros compositores outra implementacao entra aqui.
class WindowTracker : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual bool start() = 0;
    virtual void stop() = 0;
    const TibiaWindowInfo &current() const { return current_; }

signals:
    void changed(const TibiaWindowInfo &info);

protected:
    void publish(const TibiaWindowInfo &info) { if (!(info == current_)) { current_ = info; emit changed(current_); } }

private:
    TibiaWindowInfo current_;
};
