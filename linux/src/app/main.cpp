#include "MainWindow.h"
#include "Theme.h"
#include <QApplication>
#include <QIcon>
#include <QTimer>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("TibiaScarabEye");
    app.setDesktopFileName("tibia-scarab-eye");
    app.setQuitOnLastWindowClosed(true);
    // Instalado, o icone vem do tema (hicolor); rodando da pasta de build, do recurso embutido.
    app.setWindowIcon(QIcon::fromTheme("tibia-scarab-eye", QIcon(":/app-icon.png")));
    Theme::install(app);
    MainWindow window;
    window.show();
    for (const QString &arg : app.arguments())
        if (arg.startsWith("--editor-shot=")) window.scheduleEditorShot(arg.mid(14));
        else if (arg.startsWith("--main-shot=")) // diagnostico: grava a janela principal depois de 4 s e sai
            QTimer::singleShot(4000, &app, [&window, path = arg.mid(12)] { window.grab().save(path); QApplication::quit(); });
    return app.exec();
}
