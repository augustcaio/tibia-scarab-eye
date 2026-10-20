#pragma once
#include <QString>

// Porte de TibiaLocator.ParseTitle: o titulo e "Tibia" (sem personagem) ou "Tibia - Nome". Abas de navegador com
// "Tibia - ..." no titulo nao enganam porque a janela tambem precisa ser do processo "client".
namespace TibiaTitle {
bool parse(const QString &title, QString *character);
bool isClientProcess(const QString &processName);
}
