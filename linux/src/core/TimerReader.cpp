#include "TimerReader.h"
#include <algorithm>
#include <map>
#include <vector>

namespace {

constexpr int GlyphHeight = 8, MaxMismatch = 1;

// Um caractere de 8 linhas de altura (a linha de texto), mas so as 'rows' sao comparadas, a partir da linha 'top'. Os que nao tem
// linhas em branco em cima (todos os digitos) usam top = 0 e 8 linhas; o 'm' so tem 6, porque as 2 de cima ficam logo embaixo do
// sprite do item e pixels claros dele vazam para la: exigir que estejam vazias fazia o 'm' falhar em itens reais.
struct Glyph { QChar ch; int width; int top; int height; std::vector<bool> bits; };

Glyph makeGlyph(QChar ch, std::initializer_list<const char *> rows, int top = 0) {
    Glyph g{ch, int(std::char_traits<char>::length(*rows.begin())), top, int(rows.size()), {}};
    g.bits.resize(size_t(g.width) * g.height);
    int y = 0;
    for (const char *row : rows) { for (int x = 0; x < g.width; x++) g.bits[size_t(y) * g.width + x] = row[x] == '#'; y++; }
    return g;
}

const std::vector<Glyph> &glyphs() {
    static const std::vector<Glyph> list = {
        makeGlyph('0', {".####.", "##..##", "##..##", "##..##", "##..##", "##..##", "##..##", ".####."}),
        makeGlyph('1', {".##.", "###.", ".##.", ".##.", ".##.", ".##.", ".##.", "####"}),
        makeGlyph('2', {".####.", "##..##", "....##", "...##.", "..##..", ".##...", "##....", "######"}),
        makeGlyph('3', {".####.", "##..##", "....##", "..###.", "....##", "....##", "##..##", ".####."}),
        makeGlyph('4', {"....#.", "...##.", "..###.", ".#.##.", "#..##.", "######", "...##.", "...##."}),
        makeGlyph('5', {".#####", ".##...", ".##...", ".####.", "....##", "....##", "##..##", ".####."}),
        makeGlyph('8', {".####.", "##..##", "##..##", ".####.", "##..##", "##..##", "##..##", ".####."}),
        makeGlyph('7', {"######", "....##", "...##.", "...##.", "..##..", "..##..", ".##...", ".##..."}),
        makeGlyph('9', {".####.", "##..##", "##..##", "##..##", ".#####", "....##", "...##.", ".###.."}), // do "29m" de um cliente real
        makeGlyph('m', {"#####.###.", "##..##..##", "##..##..##", "##..##..##", "##..##..##", "##..##..##"}, 2),
    };
    return list;
}

struct Hit { int x, y, width, mismatch; QChar ch; };

int compare(const std::vector<char> &mask, int stride, int left, int lineTop, const Glyph &g) {
    int mismatch = 0;
    const int top = lineTop + g.top;
    for (int y = 0; y < g.height; y++)
        for (int x = 0; x < g.width; x++)
            if ((mask[size_t(top + y) * stride + left + x] != 0) != g.bits[size_t(y) * g.width + x] && ++mismatch > MaxMismatch) return mismatch;
    return mismatch;
}

std::vector<Hit> nonOverlapping(std::vector<Hit> row) {
    std::stable_sort(row.begin(), row.end(), [](const Hit &a, const Hit &b) { return a.x != b.x ? a.x < b.x : a.mismatch < b.mismatch; });
    std::vector<Hit> chosen;
    for (const Hit &hit : row) {
        if (!chosen.empty()) {
            Hit &last = chosen.back();
            if (hit.x < last.x + last.width) { if (hit.mismatch < last.mismatch) last = hit; continue; }
        }
        chosen.push_back(hit);
    }
    return chosen;
}

} // namespace

namespace TimerReader {

bool isText(const PixelBuffer &area, int x, int y) {
    const uint8_t *p = area.data() + (size_t(y) * area.width() + x) * 4;
    int b = p[0], g = p[1], r = p[2];
    int max = std::max({r, g, b}), min = std::min({r, g, b});
    return (r * 299 + g * 587 + b * 114) / 1000 >= 150 && max - min <= 45;
}

QString describe(const PixelBuffer &area) {
    QString out;
    for (int y = std::max(0, area.height() - 14); y < area.height(); y++) {
        for (int x = 0; x < area.width(); x++) out += isText(area, x, y) ? '#' : '.';
        out += '\n';
    }
    while (out.endsWith('\n')) out.chop(1);
    return out;
}

TimerReading read(const PixelBuffer &area, QPoint sprite) {
    // So a faixa logo embaixo do desenho do item e lida, para o texto do slot do lado nao se misturar.
    const QRect band = QRect(sprite.x() - 3, sprite.y() + 19, 38, 14).intersected(QRect(0, 0, area.width(), area.height()));
    const QString text = readText(area, band);
    return text.isNull() ? TimerReading{} : parse(text);
}

TimerReading readCooldown(const PixelBuffer &area, QPoint icon) {
    // shortcut: faixa chutada (o icone de 32 linhas e mais 14 embaixo, 3 px de folga dos lados) sem captura real do slot da magia;
    // ajustar aqui quando houver um quadro do jogo com a magia em recarga.
    const QRect band = QRect(icon.x() - 3, icon.y(), 38, 32 + 14).intersected(QRect(0, 0, area.width(), area.height()));
    const QString text = readText(area, band);
    return text.isNull() ? TimerReading{} : parseCooldown(text);
}

TimerReading parseCooldown(const QString &text) {
    bool ok = false;
    const int seconds = text.toInt(&ok);
    if (ok && !text.isEmpty() && text.size() <= 2 && text[0].isDigit() && text.back().isDigit() && seconds <= 59) return {text, seconds, true};
    return parse(text);
}

QStringList rows(QChar ch) {
    for (const Glyph &g : glyphs())
        if (g.ch == ch) {
            QStringList out;
            for (int y = 0; y < GlyphHeight; y++) { // sempre 8 linhas: o que fica em branco em cima do 'm' volta como pontos
                QString row;
                const int gy = y - g.top;
                for (int x = 0; x < g.width; x++) row += gy >= 0 && gy < g.height && g.bits[size_t(gy) * g.width + x] ? '#' : '.';
                out << row;
            }
            return out;
        }
    return {};
}

QString readText(const PixelBuffer &area, const QRect &band) {
    if (band.width() < 8 || band.height() < GlyphHeight) return {};
    const int bl = band.x(), bt = band.y(), br = band.x() + band.width(), bb = band.y() + band.height();
    std::vector<char> mask(size_t(area.width()) * area.height(), 0);
    for (int y = bt; y < bb; y++) for (int x = bl; x < br; x++) mask[size_t(y) * area.width() + x] = isText(area, x, y);
    std::map<int, std::vector<Hit>> byRow; // por linha (y crescente, como a ordem de insercao do original)
    for (int y = bt; y <= bb - GlyphHeight; y++)
        for (int x = bl; x < br; x++)
            for (const Glyph &g : glyphs()) {
                if (x + g.width > br) continue;
                const int mismatch = compare(mask, area.width(), x, y, g);
                if (mismatch <= MaxMismatch) byRow[y].push_back({x, y, g.width, mismatch, g.ch});
            }
    QString best;
    size_t bestCount = 0;
    for (auto &[y, hits] : byRow) {
        const auto chosen = nonOverlapping(hits);
        if (chosen.size() > bestCount) { bestCount = chosen.size(); best.clear(); for (const Hit &h : chosen) best += h.ch; }
    }
    return best;
}

TimerReading parse(const QString &text) {
    const int m = text.indexOf('m');
    if (m <= 0 || text.indexOf('m', m + 1) >= 0) return {};
    bool ok = false;
    const int minutes = text.left(m).toInt(&ok);
    if (!ok || text.left(m).trimmed() != text.left(m) || minutes < 1 || minutes > 99) return {};
    const QString tail = text.mid(m + 1);
    if (tail.isEmpty()) return {text, minutes * 60, false};
    const int seconds = tail.toInt(&ok);
    if (!ok || tail.size() != 2 || seconds > 59 || minutes > 9 || tail[0] == '+' || tail[0] == '-') return {};
    return {text, minutes * 60 + seconds, true};
}

} // namespace TimerReader
