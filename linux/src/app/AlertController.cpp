#include "AlertController.h"
#include "Paths.h"
#include <QDateTime>
#include <QDir>

AlertController::AlertController(QObject *parent)
    : QObject(parent),
      settings_(AlertSettings::load(Paths::alertsFile())),
      log_(Paths::alertLogFile()),
      sound_(Paths::soundFolders()),
      monitor_(&sound_, [this] { return now(); },
               [](PlasmaItem item) { return SpriteTemplate::fromResource(PlasmaInfo::spriteResource(item)); },
               [this](const QString &message) { log_.write(message); }) {
    // Timers ilegiveis viram imagens em <dados>/unreadable-timers (no maximo 40): o que falta na tabela de glifos aparece ali.
    monitor_.setUnreadableSink([](PlasmaItem item, const PixelBuffer &area) {
        const QString dir = Paths::dataDir() + "/unreadable-timers";
        QDir().mkpath(dir);
        if (QDir(dir).entryList({"*.png"}, QDir::Files).size() >= 40) return;
        QImage image(area.data(), area.width(), area.height(), area.width() * 4, QImage::Format_ARGB32);
        image.save(QString("%1/%2-%3.png").arg(dir, PlasmaInfo::soundPrefix(item), QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz")));
    });
    sound_.preload();
    for (PlasmaItem item : PlasmaInfo::All) monitor_.setEnabled(item, settings_.isEnabled(item));
    timer_.setInterval(500);
    connect(&timer_, &QTimer::timeout, this, &AlertController::tick);
    timer_.start();
}

void AlertController::setEnabled(PlasmaItem item, bool enabled) {
    settings_.set(item, enabled);
    settings_.save(Paths::alertsFile());
    monitor_.setEnabled(item, enabled);
    emit updated();
}

void AlertController::setProviders(std::function<QImage()> frame, std::function<QList<RegionSpec>()> regions) {
    frame_ = std::move(frame);
    regions_ = std::move(regions);
}

void AlertController::setPaused(bool paused) {
    if (paused_ == paused) return;
    paused_ = paused;
    if (paused) { monitor_.pause(); emit updated(); }
}

void AlertController::tick() {
    if (paused_ || !frame_ || !monitor_.anyEnabled()) return;
    const QImage frame = frame_();
    if (frame.isNull()) { monitor_.tick(nullptr); emit updated(); return; }
    auto areas = std::make_shared<QList<PixelBuffer>>();
    for (const RegionSpec &region : regions_()) {
        const PixelBuffer area = PixelBuffer::fromImage(frame.copy(region.crop(frame.size())));
        if (!area.isNull()) areas->append(area);
    }
    monitor_.tick(areas);
    emit updated();
}
