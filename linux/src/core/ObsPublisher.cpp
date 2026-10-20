#include "ObsPublisher.h"
#include "Geometry.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>
#include <algorithm>

QJsonObject ObsState::toJson() const {
    QJsonArray list;
    for (const ObsRegion &r : regions)
        list.append(QJsonObject{{"Id", r.id}, {"Left", r.left}, {"Top", r.top}, {"Width", r.width}, {"Height", r.height}, {"Opacity", r.opacity},
                                {"CropX", r.cropX}, {"CropY", r.cropY}, {"CropW", r.cropW}, {"CropH", r.cropH},
                                {"ContentX", r.contentX}, {"ContentY", r.contentY}, {"ContentW", r.contentW}, {"ContentH", r.contentH}, {"Visible", r.visible}});
    return QJsonObject{{"Enabled", enabled}, {"Width", width}, {"Height", height}, {"Regions", list}};
}

ObsState Obs::buildState(const ObsInput &input) {
    ObsState state;
    if (!input.enabled || input.frame.width() < 1 || input.frame.height() < 1) return state;
    state.enabled = true;
    state.width = input.frame.width();
    state.height = input.frame.height();
    const QRect client(input.windowOrigin, input.frame);
    for (const ObsOverlay &overlay : input.overlays) {
        const RegionSpec &spec = overlay.spec;
        const QRect crop = spec.crop(input.frame);
        const QRect absoluteCrop = crop.translated(input.windowOrigin);
        const QRect clipped = absoluteCrop.intersected(client);
        if (clipped.width() < 1 || clipped.height() < 1) continue;
        const int outerW = spec.width + 2 * Border, outerH = spec.height + 2 * Border;
        // A mesma conta do desenho da overlay: o recorte encaixado dentro da borda.
        const QRect fit = Geometry::fit(crop.size(), QRect(Border, Border, std::max(1, outerW - 2 * Border), std::max(1, outerH - 2 * Border)));
        const double sx = double(fit.width()) / crop.width(), sy = double(fit.height()) / crop.height();
        ObsRegion r;
        r.id = spec.obsId;
        r.left = spec.left - client.x(); r.top = spec.top - client.y();
        r.width = outerW; r.height = outerH;
        r.opacity = spec.opacity;
        r.visible = overlay.visible;
        r.cropX = double(clipped.x() - client.x()) / client.width();
        r.cropY = double(clipped.y() - client.y()) / client.height();
        r.cropW = double(clipped.width()) / client.width();
        r.cropH = double(clipped.height()) / client.height();
        r.contentX = fit.x() + (clipped.x() - absoluteCrop.x()) * sx;
        r.contentY = fit.y() + (clipped.y() - absoluteCrop.y()) * sy;
        r.contentW = clipped.width() * sx;
        r.contentH = clipped.height() * sy;
        state.regions.append(r);
    }
    return state;
}

QString ObsPublisher::defaultPath() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/obs-layout.json"; }

ObsPublisher::ObsPublisher(QString path) : path_(std::move(path)), session_(QUuid::createUuid().toString(QUuid::Id128)) {}

bool ObsPublisher::publish(const ObsState &state, qint64 now, QString *error) {
    const QByteArray content = QJsonDocument(state.toJson()).toJson(QJsonDocument::Compact);
    // Sem mudanca e no mesmo segundo nao ha o que gravar; o heartbeat so avanca de segundo em segundo.
    if (content == previous_ && now == lastWrite_) return true;
    if (content != previous_) revision_++;
    const QJsonObject packet{{"Version", 1}, {"Revision", revision_}, {"Session", session_}, {"Heartbeat", double(now)}, {"Layout", state.toJson()}};
    QDir().mkpath(QFileInfo(path_).absolutePath());
    QSaveFile file(path_); // atomico: o script nunca le o arquivo pela metade
    if (!file.open(QIODevice::WriteOnly)) { if (error) *error = file.errorString(); return false; }
    file.write(QJsonDocument(packet).toJson(QJsonDocument::Compact));
    if (!file.commit()) { if (error) *error = file.errorString(); return false; }
    previous_ = content;
    lastWrite_ = now;
    return true;
}

bool ObsPublisher::publishDisabled(qint64 now, QString *error) { return publish(ObsState(), now, error); }
