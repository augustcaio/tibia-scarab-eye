#include "RegionSpec.h"
#include <algorithm>
#include <cmath>

bool RegionSpec::sameAs(const RegionSpec &o) const {
    return name == o.name && obsId == o.obsId && obsTitle == o.obsTitle && x == o.x && y == o.y && w == o.w && h == o.h
        && left == o.left && top == o.top && width == o.width && height == o.height && opacity == o.opacity && hidden == o.hidden && locked == o.locked;
}

QRect RegionSpec::crop(QSize size) const {
    auto r = [](double v) { return int(std::nearbyint(v)); };
    int l = std::max(0, std::min(size.width() - 1, r(x * size.width())));
    int t = std::max(0, std::min(size.height() - 1, r(y * size.height())));
    int rt = std::max(l + 1, std::min(size.width(), r((x + w) * size.width())));
    int b = std::max(t + 1, std::min(size.height(), r((y + h) * size.height())));
    return QRect(l, t, rt - l, b - t);
}

bool RegionSpec::isValid() const {
    auto finite = [](double v) { return std::isfinite(v); };
    return !(name.trimmed().isEmpty() || name.size() > 80 || !finite(x) || !finite(y) || !finite(w) || !finite(h) || x < 0 || y < 0 || w <= 0 || h <= 0
        || x + w > 1.00001 || y + h > 1.00001 || width < 32 || height < 20 || width > 10000 || height > 10000 || opacity < 20 || opacity > 100);
}

QJsonObject RegionSpec::toJson() const {
    return QJsonObject{{"Name", name}, {"ObsId", obsId}, {"ObsTitle", obsTitle}, {"X", x}, {"Y", y}, {"W", w}, {"H", h},
        {"Left", left}, {"Top", top}, {"Width", width}, {"Height", height}, {"Opacity", opacity}, {"Hidden", hidden}, {"Locked", locked}};
}

std::optional<RegionSpec> RegionSpec::fromJson(const QJsonObject &o) {
    RegionSpec s;
    s.name = o["Name"].toString();
    s.obsId = o["ObsId"].toString();
    s.obsTitle = o["ObsTitle"].toString();
    s.x = o["X"].toDouble(); s.y = o["Y"].toDouble(); s.w = o["W"].toDouble(); s.h = o["H"].toDouble();
    s.left = o["Left"].toInt(); s.top = o["Top"].toInt(); s.width = o["Width"].toInt(); s.height = o["Height"].toInt();
    s.opacity = o.contains("Opacity") ? o["Opacity"].toInt() : 100; // layouts antigos nao tinham o campo
    s.hidden = o["Hidden"].toBool(); s.locked = o["Locked"].toBool();
    if (!s.isValid()) return std::nullopt;
    return s;
}
