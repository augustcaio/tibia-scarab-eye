#include "KWinWindowTracker.h"
#include "TibiaTitle.h"
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

namespace {
const char *ServiceName = "br.tibiascarabeye.Tracker";
const char *PluginName = "tibia-scarab-eye-tracker";

QRect rectOf(const QJsonObject &o) { return QRect(o["x"].toInt(), o["y"].toInt(), o["w"].toInt(), o["h"].toInt()); }
}

KWinWindowTracker::KWinWindowTracker(QObject *parent) : WindowTracker(parent) {}

bool KWinWindowTracker::start() {
    auto bus = QDBusConnection::sessionBus();
    if (!registered_) {
        // O nome do servico precisa existir antes do script chamar Update.
        if (!bus.registerService(ServiceName) || !bus.registerObject("/Tracker", ServiceName, this, QDBusConnection::ExportAllSlots)) return false;
        registered_ = true;
    }
    // O KWin le o script de um arquivo: grava o recurso embutido numa pasta de runtime.
    QString dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (dir.isEmpty()) dir = QDir::tempPath();
    dir += "/tibia-scarab-eye";
    QDir().mkpath(dir);
    scriptPath_ = dir + "/tibia-tracker.js";
    QFile resource(":/tibia-tracker.js");
    if (!resource.open(QIODevice::ReadOnly)) return false;
    QFile out(scriptPath_);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    out.write(resource.readAll());
    out.close();

    QDBusInterface scripting("org.kde.KWin", "/Scripting", "org.kde.kwin.Scripting", bus);
    if (!scripting.isValid()) return false;
    scripting.call("unloadScript", PluginName); // sobra de uma execucao que caiu
    QDBusReply<int> id = scripting.call("loadScript", scriptPath_, PluginName);
    if (!id.isValid() || id.value() < 0) return false;
    QDBusInterface script("org.kde.KWin", QString("/Scripting/Script%1").arg(id.value()), "org.kde.kwin.Script", bus);
    script.call("run");
    loaded_ = true;
    return true;
}

void KWinWindowTracker::stop() {
    if (loaded_) {
        QDBusInterface scripting("org.kde.KWin", "/Scripting", "org.kde.kwin.Scripting", QDBusConnection::sessionBus());
        scripting.call("unloadScript", PluginName);
        loaded_ = false;
    }
    if (registered_) {
        QDBusConnection::sessionBus().unregisterObject("/Tracker");
        QDBusConnection::sessionBus().unregisterService(ServiceName);
        registered_ = false;
    }
}

void KWinWindowTracker::Update(const QString &json) {
    const QJsonObject o = QJsonDocument::fromJson(json.toUtf8()).object();
    TibiaWindowInfo info;
    if (o["found"].toBool()) {
        info.title = o["caption"].toString();
        // Defesa em profundidade: o script ja filtra, mas o titulo precisa ter a forma do cliente.
        QString who;
        if (!TibiaTitle::parse(info.title, &who)) { publish(info); return; }
        info.found = true;
        info.character = who;
        info.frame = rectOf(o["frame"].toObject());
        info.client = rectOf(o["client"].toObject());
        info.minimized = o["minimized"].toBool();
        info.fullscreen = o["fullscreen"].toBool();
        info.active = o["active"].toBool();
    }
    publish(info);
}
