#pragma once
#include <QImage>
#include <QSize>
#include <cstdint>
#include <vector>

// Quadro de pixels BGRA (4 bytes por pixel, sem folga entre linhas). E o formato que o PipeWire entrega (BGRx/BGRA)
// e o QImage::Format_ARGB32 em little-endian, entao nenhuma conversao de canais e necessaria.
class PixelBuffer {
public:
    PixelBuffer() = default;
    PixelBuffer(int width, int height, std::vector<uint8_t> bgra);
    static PixelBuffer fromImage(const QImage &image);
    // Recorta uma regiao (limitada ao quadro); vazio se a regiao nao toca o quadro.
    PixelBuffer crop(const QRect &region) const;

    int width() const { return w_; }
    int height() const { return h_; }
    bool isNull() const { return w_ < 1; }
    const uint8_t *data() const { return bgra_.data(); }
    const std::vector<uint8_t> &bytes() const { return bgra_; }
    // Janelas que o sistema nao consegue copiar saem pretas: sem uma amostra de cor nao ha leitura.
    bool isBlank() const;

private:
    int w_ = 0, h_ = 0;
    std::vector<uint8_t> bgra_;
};
