#include "SpriteTemplate.h"
#include <algorithm>
#include <cstdlib>

namespace {
// A area recortada pode errar a posicao do slot por alguns pixels; a busca olha um pouco alem dela.
constexpr int Margin = 2, MinOpaquePixels = 64;
}

std::shared_ptr<SpriteTemplate> SpriteTemplate::fromImage(const QImage &image, int tolerance) {
    if (image.isNull()) return nullptr;
    const PixelBuffer frame = PixelBuffer::fromImage(image);
    std::vector<Px> list;
    for (int y = 0; y < std::min(frame.height(), SpriteRows); y++)
        for (int x = 0; x < frame.width(); x++) {
            const uint8_t *p = frame.data() + (size_t(y) * frame.width() + x) * 4;
            if (p[3] >= 128) list.push_back({x, y, p[0], p[1], p[2]});
        }
    if (list.size() < MinOpaquePixels) return nullptr;
    return std::shared_ptr<SpriteTemplate>(new SpriteTemplate(std::move(list), frame.width(), std::min(frame.height(), SpriteRows), tolerance));
}

std::shared_ptr<SpriteTemplate> SpriteTemplate::fromResource(const QString &path, int tolerance) {
    return fromImage(QImage(path), tolerance);
}

bool SpriteTemplate::locate(const PixelBuffer &area, QPoint *at) const {
    *at = QPoint();
    const int lastX = area.width() - width_, lastY = area.height() - height_;
    int best = tolerance_ * 3 * int(opaque_.size()) + 1;
    bool found = false;
    for (int y = 0; y <= lastY; y++)
        for (int x = 0; x <= lastX; x++) {
            const int d = distance(area, x, y, best - 1);
            if (d < best) { best = d; *at = QPoint(x, y); found = true; }
        }
    return found;
}

bool SpriteTemplate::find(const QList<PixelBuffer> &areas) const {
    for (const PixelBuffer &a : areas) if (findIn(a)) return true;
    return false;
}

bool SpriteTemplate::find(const PixelBuffer &frame, const QList<QRect> &areas) const {
    for (const QRect &a : areas) if (find(frame, a)) return true;
    return false;
}

bool SpriteTemplate::find(const PixelBuffer &frame, QRect area) const {
    area = area.adjusted(-Margin, -Margin, Margin, Margin).intersected(QRect(0, 0, frame.width(), frame.height()));
    if (area.width() < 1 || area.height() < 1) return false;
    const int lastX = area.x() + area.width() - width_, lastY = area.y() + area.height() - height_, limit = tolerance_ * 3 * int(opaque_.size());
    for (int y = area.y(); y <= lastY; y++)
        for (int x = area.x(); x <= lastX; x++)
            if (distance(frame, x, y, limit) <= limit) return true;
    return false;
}

// Soma das diferencas absolutas nos tres canais; para assim que passa do limite.
int SpriteTemplate::distance(const PixelBuffer &frame, int left, int top, int limit) const {
    int sum = 0;
    const uint8_t *data = frame.data();
    for (const Px &p : opaque_) {
        const uint8_t *at = data + (size_t(top + p.y) * frame.width() + left + p.x) * 4;
        sum += std::abs(at[0] - p.b) + std::abs(at[1] - p.g) + std::abs(at[2] - p.r);
        if (sum > limit) return sum;
    }
    return sum;
}
