#pragma once
#include "PixelBuffer.h"
#include <QList>
#include <QPoint>
#include <QRect>
#include <memory>
#include <vector>

// Um sprite (32x32, fundo transparente) a procurar nas areas recortadas. So os pixels opacos contam, comparados cor a cor;
// vale como "a vista" quando a diferenca media por canal fica dentro da tolerancia. Tamanho 1:1. So as 22 linhas de cima
// entram na comparacao: embaixo o Tibia escreve o tempo restante por cima do desenho.
class SpriteTemplate {
public:
    static constexpr int DefaultTolerance = 40;
    static constexpr int SpriteRows = 22;

    // nullptr se a imagem nao carrega ou tem pixels opacos de menos para ser reconhecida.
    static std::shared_ptr<SpriteTemplate> fromImage(const QImage &image, int tolerance = DefaultTolerance);
    static std::shared_ptr<SpriteTemplate> fromResource(const QString &path, int tolerance = DefaultTolerance);

    int width() const { return width_; }
    int height() const { return height_; }
    int tolerance() const { return tolerance_; }
    int opaquePixels() const { return int(opaque_.size()); }

    // Onde o sprite esta: a posicao de menor diferenca dentro da tolerancia (canto de cima do desenho).
    bool locate(const PixelBuffer &area, QPoint *at) const;
    bool findIn(const PixelBuffer &area) const { return find(area, QRect(0, 0, area.width(), area.height())); }
    bool find(const QList<PixelBuffer> &areas) const;
    bool find(const PixelBuffer &frame, const QList<QRect> &areas) const;
    bool find(const PixelBuffer &frame, QRect area) const;

private:
    struct Px { int x, y; uint8_t b, g, r; };
    SpriteTemplate(std::vector<Px> opaque, int width, int height, int tolerance) : opaque_(std::move(opaque)), width_(width), height_(height), tolerance_(tolerance) {}
    int distance(const PixelBuffer &frame, int left, int top, int limit) const;

    std::vector<Px> opaque_;
    int width_, height_, tolerance_;
};
