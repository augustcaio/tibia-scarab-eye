#include "Hotkeys.h"
#include <KGlobalAccel>
#include <QAction>

Hotkeys::Hotkeys(QObject *parent) : QObject(parent) {
    auto make = [this](const char *id, const QString &text, const QKeySequence &key, void (Hotkeys::*signal)(), bool *bound) {
        auto *action = new QAction(text, this);
        action->setObjectName(id);
        KGlobalAccel::self()->setDefaultShortcut(action, {key});
        KGlobalAccel::self()->setShortcut(action, {key});
        connect(action, &QAction::triggered, this, signal);
        *bound = KGlobalAccel::self()->shortcut(action).contains(key);
    };
    make("toggle-mode", tr("Alternar edição e jogo"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F8), &Hotkeys::toggleMode, &modeBound_);
    make("toggle-visibility", tr("Mostrar ou ocultar as overlays"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F9), &Hotkeys::toggleVisibility, &visibilityBound_);
}
