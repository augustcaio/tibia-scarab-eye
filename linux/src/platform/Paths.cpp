#include "Paths.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

QString Paths::dataDir() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); }
QString Paths::presetsFile() { return dataDir() + "/presets.json"; }
QString Paths::alertsFile() { return dataDir() + "/alerts.json"; }
QString Paths::alertLogFile() { return dataDir() + "/alerts.log"; }

QStringList Paths::soundFolders() {
    QStringList list{dataDir() + "/sounds", QCoreApplication::applicationDirPath() + "/../share/tibia-scarab-eye/sounds"};
#ifdef TSE_DEV_SOUNDS_DIR
    list << QStringLiteral(TSE_DEV_SOUNDS_DIR);
#endif
    return list;
}

QString Paths::obsScript() {
    QStringList candidates{QCoreApplication::applicationDirPath() + "/../share/tibia-scarab-eye/obs/TibiaScarabEye.lua"};
#ifdef TSE_DEV_OBS_SCRIPT
    candidates << QStringLiteral(TSE_DEV_OBS_SCRIPT);
#endif
    for (const QString &c : candidates) if (QFile::exists(c)) return QDir::cleanPath(c);
    return {};
}

bool Paths::isObsRunning() {
    const QDir proc("/proc");
    for (const QString &entry : proc.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        bool number = false;
        entry.toInt(&number);
        if (!number) continue;
        QFile comm(proc.filePath(entry + "/comm"));
        if (comm.open(QIODevice::ReadOnly) && comm.readAll().trimmed() == "obs") return true;
    }
    return false;
}
