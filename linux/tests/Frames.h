#pragma once
// Quadros de pixels sinteticos: fundo de slot escuro com o sprite de um item numa posicao e, opcionalmente, o tempo restante
// que o Tibia escreve embaixo dele ("1m28"). Porte de Frames.cs.
#include "PlasmaTimer.h"
#include "PixelBuffer.h"
#include "SpriteTemplate.h"
#include <QPainter>
#include <vector>

struct Placed { PlasmaItem item; QPoint at; QString text; };

namespace Frames {
inline const QColor SlotBackground(30, 30, 28);
inline const QColor TextColor(205, 208, 205);

// Desenha o texto como o jogo: caracteres de 8 linhas, uma coluna de folga entre eles, 22 linhas abaixo do topo do sprite.
inline void drawText(QImage &image, QPoint sprite, const QString &text) {
    int x = sprite.x() + 1;
    for (QChar ch : text) {
        const QStringList rows = TimerReader::rows(ch);
        Q_ASSERT_X(!rows.isEmpty(), "Frames", "sem desenho para o caractere");
        for (int y = 0; y < rows.size(); y++)
            for (int c = 0; c < rows[y].size(); c++)
                if (rows[y][c] == '#' && x + c < image.width() && sprite.y() + 22 + y < image.height()) image.setPixelColor(x + c, sprite.y() + 22 + y, TextColor);
        x += rows[0].size() + 1;
    }
}

inline PixelBuffer withTimers(int width, int height, const std::vector<Placed> &sprites) {
    QImage image(width, height, QImage::Format_ARGB32);
    image.fill(SlotBackground);
    {
        QPainter painter(&image);
        for (const Placed &p : sprites) painter.drawImage(p.at, QImage(PlasmaInfo::spriteResource(p.item)).convertToFormat(QImage::Format_ARGB32));
    }
    for (const Placed &p : sprites) if (!p.text.isNull()) drawText(image, p.at, p.text);
    return PixelBuffer::fromImage(image);
}
inline PixelBuffer with(int width, int height, const std::vector<std::pair<PlasmaItem, QPoint>> &sprites) {
    std::vector<Placed> items;
    for (auto &[item, at] : sprites) items.push_back({item, at, QString()});
    return withTimers(width, height, items);
}
inline PixelBuffer empty(int width = 200, int height = 150) { return with(width, height, {}); }
inline std::shared_ptr<SpriteTemplate> templ(PlasmaItem item) { return SpriteTemplate::fromResource(PlasmaInfo::spriteResource(item)); }
} // namespace Frames
