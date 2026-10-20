#pragma once
#include <QString>
#include <QStringList>

// Onde o app guarda e procura arquivos (XDG): ~/.local/share/TibiaScarabEye no lugar de %LOCALAPPDATA%\TibiaScarabEye.
namespace Paths {
QString dataDir();
QString presetsFile();
QString alertsFile();
QString alertLogFile();
// Pastas de sons em ordem de prioridade: a do usuario, a instalada e a do repositorio (build de desenvolvimento).
QStringList soundFolders();
// O script do OBS (Lua): instalado em ../share/tibia-scarab-eye/obs; no build de desenvolvimento, o do repositorio. Vazio se nao existe.
QString obsScript();
// O OBS esta aberto? (ele reescreveria a colecao de cenas ao fechar, entao o app nao a edita nesse caso)
bool isObsRunning();
}
