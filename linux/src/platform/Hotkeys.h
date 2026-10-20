#pragma once
#include <QObject>

// Atalhos globais (funcionam com a janela do app minimizada). No KDE, via KGlobalAccel; o usuario pode remapear
// em Configuracoes do Sistema > Atalhos.
class Hotkeys : public QObject {
    Q_OBJECT
public:
    explicit Hotkeys(QObject *parent = nullptr);
    // true se os atalhos ficaram com as teclas pedidas (Ctrl+Shift+F8 e F9, como no app Windows).
    bool toggleModeBound() const { return modeBound_; }
    bool toggleVisibilityBound() const { return visibilityBound_; }

signals:
    void toggleMode();
    void toggleVisibility();

private:
    bool modeBound_ = false, visibilityBound_ = false;
};
