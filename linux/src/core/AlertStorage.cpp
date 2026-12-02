#include "AlertStorage.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QTextStream>

AlertSettings AlertSettings::load(const QString &path) {
    QFile f(path);
    if (!f.exists() || f.size() > 64 * 1024 || !f.open(QIODevice::ReadOnly)) return {};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isObject() || doc.object()["Version"].toInt() != 1) return {};
    const QJsonObject o = doc.object();
    AlertSettings s;
    s.collarEnabled = o.contains("CollarEnabled") ? o["CollarEnabled"].toBool() : true;
    s.ringEnabled = o.contains("RingEnabled") ? o["RingEnabled"].toBool() : true;
    s.executionersThrowEnabled = o.contains("ExecutionersThrowEnabled") ? o["ExecutionersThrowEnabled"].toBool() : true;
    return s;
}

bool AlertSettings::save(const QString &path) const {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path); // atomica, como nos presets
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(QJsonDocument(QJsonObject{{"Version", version}, {"CollarEnabled", collarEnabled}, {"RingEnabled", ringEnabled},
                                  {"ExecutionersThrowEnabled", executionersThrowEnabled}}).toJson(QJsonDocument::Compact));
    return f.commit();
}

AlertLog::AlertLog(QString path, Now now) : path_(std::move(path)), now_(now ? std::move(now) : [] { return QDateTime::currentDateTime(); }) {
    QFileInfo info(path_);
    if (info.exists() && info.size() > 256 * 1024) QFile::remove(path_);
}

void AlertLog::write(const QString &message) {
    QDir().mkpath(QFileInfo(path_).absolutePath());
    QFile f(path_);
    if (!f.open(QIODevice::Append | QIODevice::Text)) return;
    QTextStream(&f) << now_().toString("yyyy-MM-dd HH:mm:ss.zzz") << "  " << message << "\n";
}
