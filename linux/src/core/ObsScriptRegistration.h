#pragma once
#include <QString>
#include <functional>

// Porte de installer/obs-script.ps1: o OBS nao tem pasta de carga automatica; os scripts carregados ficam em
// "modules"."scripts-tool" do JSON da colecao de cenas ativa. O JSON e editado como texto (so a lista de scripts), validado antes
// de gravar, e a colecao ganha um backup "<arquivo>.scarab-eye.bak".
namespace ObsScriptRegistration {

enum class Result { Ok, Error, NoCollection, ObsRunning };
enum class Action { Register, Unregister };

// Edicao do texto do JSON (puras, testadas): devolvem o texto novo (igual ao antigo se nada mudou).
QString addEntry(const QString &text, const QString &scriptPath);
QString removeEntry(const QString &text, const QString &scriptPath);
// Os caminhos da lista "scripts-tool" (vazio se o JSON nao for valido; 'ok' diz se foi).
QStringList scriptEntries(const QString &json, bool *ok = nullptr);

// A colecao de cenas ativa em <obsConfig>/basic/scenes (SceneCollectionFile de user.ini/global.ini, ou a unica que existir).
QString activeCollection(const QString &obsConfig);

// Registra ou remove o script na colecao ativa. 'obsRunning' diz se o OBS esta aberto (ele reescreveria o arquivo ao fechar).
Result apply(Action action, const QString &scriptPath, const QString &obsConfig, const std::function<bool()> &obsRunning, QString *message = nullptr);

// As pastas de configuracao do OBS que existem (instalacao nativa; o Flatpak nao enxerga a pasta do programa).
QStringList obsConfigDirs();
}
