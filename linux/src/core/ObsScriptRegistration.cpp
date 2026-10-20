#include "ObsScriptRegistration.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

namespace ObsScriptRegistration {
namespace {

// "C:\x" -> "C:/x", e aspas escapadas, como o ConvertTo-JsonString do original (sem as aspas de fora).
QString jsonEscaped(const QString &value) {
    QString v = value;
    v.replace('\\', '/');
    v.replace('"', "\\\"");
    return v;
}

QString entryText(const QString &path) { return "{\"path\": \"" + jsonEscaped(path) + "\", \"settings\": {}}"; }

bool startsWithClosing(const QString &text, int from, QChar closer) {
    for (int i = from; i < text.size(); i++) {
        if (text[i].isSpace()) continue;
        return text[i] == closer;
    }
    return false;
}

} // namespace

QStringList scriptEntries(const QString &json, bool *ok) {
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &error);
    if (ok) *ok = error.error == QJsonParseError::NoError && doc.isObject();
    QStringList paths;
    for (const QJsonValue &v : doc.object()["modules"].toObject()["scripts-tool"].toArray()) paths << v.toObject()["path"].toString();
    return paths;
}

QString addEntry(const QString &text, const QString &scriptPath) {
    const QString name = QFileInfo(scriptPath.contains('\\') ? QString(scriptPath).replace('\\', '/') : scriptPath).fileName();
    const QString entry = entryText(scriptPath);
    // Ja registrado (talvez de outra pasta): so troca o caminho e mantem as configuracoes do script.
    const QRegularExpression same("\"path\"\\s*:\\s*\"([^\"]*[/\\\\]" + QRegularExpression::escape(name) + ")\"");
    if (const auto m = same.match(text); m.hasMatch())
        return text.left(m.capturedStart(1)) + jsonEscaped(scriptPath) + text.mid(m.capturedEnd(1));
    const QRegularExpression list("\"scripts-tool\"\\s*:\\s*\\[");
    if (const auto m = list.match(text); m.hasMatch()) {
        const int end = m.capturedEnd();
        return QString(text).insert(end, entry + (startsWithClosing(text, end, ']') ? "" : ","));
    }
    const QRegularExpression modules("\"modules\"\\s*:\\s*\\{");
    if (const auto m = modules.match(text); m.hasMatch()) {
        const int end = m.capturedEnd();
        return QString(text).insert(end, "\"scripts-tool\": [" + entry + "]" + (startsWithClosing(text, end, '}') ? "" : ","));
    }
    const int open = text.indexOf('{');
    if (open < 0) return text;
    return QString(text).insert(open + 1, "\"modules\": {\"scripts-tool\": [" + entry + "]},");
}

QString removeEntry(const QString &text, const QString &scriptPath) {
    const QString p = QRegularExpression::escape(jsonEscaped(scriptPath));
    const QString obj = "\\{\\s*\"path\"\\s*:\\s*\"" + p + "\"\\s*,\\s*\"settings\"\\s*:\\s*\\{[^{}]*\\}\\s*\\}";
    QString after = text;
    // Com virgula depois, com virgula antes, ou sozinha na lista (so a primeira ocorrencia, como no original).
    for (const QString &pattern : {obj + "\\s*,", ",\\s*" + obj, obj}) {
        const auto m = QRegularExpression(pattern).match(text);
        if (m.hasMatch()) return QString(text).remove(m.capturedStart(), m.capturedLength());
    }
    return after;
}

QString activeCollection(const QString &obsConfig) {
    const QDir scenes(obsConfig + "/basic/scenes");
    for (const char *ini : {"user.ini", "global.ini"}) {
        QFile f(obsConfig + "/" + ini);
        if (!f.open(QIODevice::ReadOnly)) continue;
        const QRegularExpression line("^SceneCollectionFile=(.+\\.json)\\s*$");
        for (const QString &l : QString::fromUtf8(f.readAll()).split('\n')) {
            const auto m = line.match(l.trimmed());
            if (m.hasMatch() && QFile::exists(scenes.filePath(m.captured(1)))) return scenes.filePath(m.captured(1));
        }
    }
    const QStringList all = scenes.entryList({"*.json"}, QDir::Files);
    return all.size() == 1 ? scenes.filePath(all.first()) : QString();
}

Result apply(Action action, const QString &scriptPath, const QString &obsConfig, const std::function<bool()> &obsRunning, QString *message) {
    auto say = [&](const QString &m) { if (message) *message = m; };
    if (!QDir(obsConfig + "/basic/scenes").exists()) return Result::NoCollection;
    const QString file = activeCollection(obsConfig);
    if (file.isEmpty()) return Result::NoCollection;
    if (obsRunning && obsRunning()) return Result::ObsRunning;

    QFile in(file);
    if (!in.open(QIODevice::ReadOnly)) { say(in.errorString()); return Result::Error; }
    const QString text = QString::fromUtf8(in.readAll());
    in.close();
    const QString result = action == Action::Register ? addEntry(text, scriptPath) : removeEntry(text, scriptPath);
    if (result == text) return Result::Ok;

    // So grava se continua sendo JSON valido e a lista ficou como esperado.
    bool valid = false;
    const QStringList entries = scriptEntries(result, &valid);
    const bool present = entries.contains(QString(scriptPath).replace('\\', '/'));
    if (!valid) { say("o JSON ficou invalido"); return Result::Error; }
    if (action == Action::Register && !present) { say("o script nao apareceu na lista"); return Result::Error; }
    if (action == Action::Unregister && present) { say("o script continuou na lista"); return Result::Error; }

    QFile::remove(file + ".scarab-eye.bak");
    QFile::copy(file, file + ".scarab-eye.bak");
    QSaveFile out(file);
    if (!out.open(QIODevice::WriteOnly)) { say(out.errorString()); return Result::Error; }
    out.write(result.toUtf8());
    if (!out.commit()) { say(out.errorString()); return Result::Error; }
    return Result::Ok;
}

QStringList obsConfigDirs() {
    QStringList dirs;
    const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/obs-studio";
    if (QDir(config + "/basic/scenes").exists()) dirs << config;
    return dirs;
}

} // namespace ObsScriptRegistration
