// Spike da Fase 0: atalhos globais no KDE via KGlobalAccel (Ctrl+Shift+F8 e F9 do app original).
// Uso: spike_shortcuts [segundos]; aperte os atalhos e veja as linhas no terminal.
#include <KGlobalAccel>
#include <QAction>
#include <QApplication>
#include <QKeySequence>
#include <QTimer>
#include <cstdio>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("tibia-scarab-eye");
    app.setDesktopFileName("tibia-scarab-eye");
    auto make = [&](const char *id, const QString &text, const QKeySequence &key) {
        auto *a = new QAction(text, &app);
        a->setObjectName(id);
        KGlobalAccel::self()->setDefaultShortcut(a, {key});
        KGlobalAccel::self()->setShortcut(a, {key});
        QObject::connect(a, &QAction::triggered, [id] { std::printf("ATALHO: %s\n", id); std::fflush(stdout); });
        std::printf("registrado %s -> %s\n", id, qPrintable(key.toString()));
    };
    make("toggle-mode", "Alternar edicao e jogo", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F8));
    make("toggle-visibility", "Mostrar ou ocultar overlays", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F9));
    std::fflush(stdout);
    QTimer::singleShot((argc > 1 ? atoi(argv[1]) : 30) * 1000, &app, &QCoreApplication::quit);
    return app.exec();
}
