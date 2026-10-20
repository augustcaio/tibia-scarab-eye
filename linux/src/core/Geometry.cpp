#include "Geometry.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <array>
#include <numeric>
#include <vector>

namespace Geometry {

namespace {

// Math.Round do .NET arredonda para o par mais proximo; nearbyint faz o mesmo no modo padrao.
int roundEven(double v) { return static_cast<int>(std::nearbyint(v)); }

QRect fromLTRB(int l, int t, int r, int b) { return QRect(l, t, r - l, b - t); }

int center(int a, int b) { return (a + b) / 2; }

QRect unite(const QRect &a, const QRect &b) {
    return fromLTRB(std::min(a.x(), b.x()), std::min(a.y(), b.y()), std::max(right(a), right(b)), std::max(bottom(a), bottom(b)));
}

std::array<int, 3> xs(const QRect &r) { return {r.x(), center(r.x(), right(r)), right(r)}; }
std::array<int, 3> ys(const QRect &r) { return {r.y(), center(r.y(), bottom(r)), bottom(r)}; }

int bestOffset(const std::array<int, 3> &mine, const QList<QRect> &others, bool horizontal, int threshold) {
    int best = 0, bestDistance = threshold + 1;
    for (const QRect &o : others)
        for (int theirs : horizontal ? xs(o) : ys(o))
            for (int m : mine) {
                int d = theirs - m;
                if (std::abs(d) < bestDistance) { bestDistance = std::abs(d); best = d; }
            }
    return bestDistance > threshold ? 0 : best;
}

void collectGuides(const std::array<int, 3> &mine, const QList<QRect> &others, bool horizontal, QList<int> *guides) {
    for (const QRect &o : others)
        for (int theirs : horizontal ? xs(o) : ys(o))
            for (int m : mine)
                if (m == theirs && !guides->contains(m)) guides->append(m);
}

} // namespace

QRect fit(QSize source, const QRect &area) {
    if (source.width() < 1 || source.height() < 1 || area.width() < 1 || area.height() < 1) return QRect();
    double scale = std::min(double(area.width()) / source.width(), double(area.height()) / source.height());
    int w = std::max(1, int(source.width() * scale)), h = std::max(1, int(source.height() * scale));
    return QRect(area.x() + (area.width() - w) / 2, area.y() + (area.height() - h) / 2, w, h);
}

QList<QRect> align(const QList<QRect> &rects, AlignKind kind) {
    QList<QRect> result;
    if (rects.isEmpty()) return result;
    QRect bounds = rects.first();
    for (const QRect &r : rects) bounds = unite(bounds, r);
    for (QRect r : rects) {
        switch (kind) {
        case AlignKind::Left: r.moveLeft(bounds.x()); break;
        case AlignKind::CenterH: r.moveLeft(bounds.x() + (bounds.width() - r.width()) / 2); break;
        case AlignKind::Right: r.moveLeft(right(bounds) - r.width()); break;
        case AlignKind::Top: r.moveTop(bounds.y()); break;
        case AlignKind::MiddleV: r.moveTop(bounds.y() + (bounds.height() - r.height()) / 2); break;
        case AlignKind::Bottom: r.moveTop(bottom(bounds) - r.height()); break;
        }
        result.append(r);
    }
    return result;
}

QList<QRect> distribute(const QList<QRect> &rects, bool horizontal) {
    QList<QRect> result = rects;
    if (rects.size() < 3) return result;
    std::vector<int> order(rects.size());
    std::iota(order.begin(), order.end(), 0);
    auto key = [&](int i) { return horizontal ? rects[i].x() + right(rects[i]) : rects[i].y() + bottom(rects[i]); };
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return key(a) < key(b); });
    const QRect &first = rects[order.front()], &last = rects[order.back()];
    int start = horizontal ? first.x() : first.y();
    int end = horizontal ? right(last) : bottom(last);
    int total = 0;
    for (int i : order) total += horizontal ? rects[i].width() : rects[i].height();
    double gap = double(end - start - total) / (order.size() - 1), cursor = start;
    for (int i : order) {
        QRect r = result[i];
        if (horizontal) { r.moveLeft(roundEven(cursor)); cursor += r.width() + gap; }
        else { r.moveTop(roundEven(cursor)); cursor += r.height() + gap; }
        result[i] = r;
    }
    return result;
}

QPoint snapToEdges(const QRect &moving, const QList<QRect> &others, int threshold, QList<int> *verticalGuides, QList<int> *horizontalGuides) {
    int dx = bestOffset(xs(moving), others, true, threshold);
    int dy = bestOffset(ys(moving), others, false, threshold);
    QRect moved = moving.translated(dx, dy);
    if (verticalGuides) collectGuides(xs(moved), others, true, verticalGuides);
    if (horizontalGuides) collectGuides(ys(moved), others, false, horizontalGuides);
    return QPoint(dx, dy);
}

QRect square(QPoint anchor, QPoint end, QSize size) {
    int dx = end.x() - anchor.x(), dy = end.y() - anchor.y();
    int side = std::max(std::abs(dx), std::abs(dy));
    side = std::min(side, std::min(dx < 0 ? anchor.x() : size.width() - anchor.x(), dy < 0 ? anchor.y() : size.height() - anchor.y()));
    return side <= 0 ? QRect() : QRect(dx < 0 ? anchor.x() - side : anchor.x(), dy < 0 ? anchor.y() - side : anchor.y(), side, side);
}

QRect slotBlock(QPoint anchor, QPoint end, QSize size, bool square) {
    int dx = end.x() - anchor.x(), dy = end.y() - anchor.y();
    if (dx == 0 && dy == 0) return QRect();
    int roomX = dx < 0 ? anchor.x() : size.width() - anchor.x();
    int roomY = dy < 0 ? anchor.y() : size.height() - anchor.y();
    int w, h;
    if (square) w = h = snapToSlots(std::max(std::abs(dx), std::abs(dy)), std::min(roomX, roomY));
    else { w = snapToSlots(std::abs(dx), roomX); h = snapToSlots(std::abs(dy), roomY); }
    return QRect(dx < 0 ? anchor.x() - w : anchor.x(), dy < 0 ? anchor.y() - h : anchor.y(), w, h);
}

int snapToSlots(int length, int max) {
    // MidpointRounding.AwayFromZero no original: std::round.
    int n = std::max(0, int(std::round(double(length - SlotSize) / SlotPitch)));
    int size = SlotSize + n * SlotPitch;
    while (size > max && n > 0) size = SlotSize + --n * SlotPitch;
    return std::max(1, std::min(size, max));
}

QPoint snapToGrid(QPoint location, int cell) {
    if (cell < 1) return location;
    return QPoint(roundEven(double(location.x()) / cell) * cell, roundEven(double(location.y()) / cell) * cell);
}

QRect clampInside(const QRect &rect, QSize bounds) {
    return QRect(std::max(0, std::min(rect.x(), bounds.width() - rect.width())), std::max(0, std::min(rect.y(), bounds.height() - rect.height())), rect.width(), rect.height());
}

QRect restore(const QRect &requested, const QRect &screenArea) {
    int w = std::min(requested.width(), screenArea.width()), h = std::min(requested.height(), screenArea.height());
    return QRect(std::max(screenArea.x(), std::min(requested.x(), right(screenArea) - w)), std::max(screenArea.y(), std::min(requested.y(), bottom(screenArea) - h)), w, h);
}

} // namespace Geometry
