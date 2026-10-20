#include "PixelBuffer.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

PixelBuffer::PixelBuffer(int width, int height, std::vector<uint8_t> bgra) : w_(width), h_(height), bgra_(std::move(bgra)) {
    if (width < 1 || height < 1 || bgra_.size() < size_t(width) * height * 4) throw std::invalid_argument("Quadro de pixels inválido.");
}

PixelBuffer PixelBuffer::fromImage(const QImage &source) {
    const QImage image = source.convertToFormat(QImage::Format_ARGB32);
    std::vector<uint8_t> bytes(size_t(image.width()) * image.height() * 4);
    for (int y = 0; y < image.height(); y++) std::memcpy(bytes.data() + size_t(y) * image.width() * 4, image.constScanLine(y), size_t(image.width()) * 4);
    return PixelBuffer(image.width(), image.height(), std::move(bytes));
}

PixelBuffer PixelBuffer::crop(const QRect &region) const {
    const QRect r = region.intersected(QRect(0, 0, w_, h_));
    if (r.width() < 1 || r.height() < 1) return {};
    std::vector<uint8_t> bytes(size_t(r.width()) * r.height() * 4);
    for (int y = 0; y < r.height(); y++) std::memcpy(bytes.data() + size_t(y) * r.width() * 4, bgra_.data() + (size_t(r.y() + y) * w_ + r.x()) * 4, size_t(r.width()) * 4);
    return PixelBuffer(r.width(), r.height(), std::move(bytes));
}

bool PixelBuffer::isBlank() const {
    for (size_t i = 0; i + 3 < bgra_.size(); i += 4 * 61)
        if (bgra_[i] != 0 || bgra_[i + 1] != 0 || bgra_[i + 2] != 0) return false;
    return true;
}
