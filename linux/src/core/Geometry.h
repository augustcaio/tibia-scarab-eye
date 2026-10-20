#pragma once
#include <QList>
#include <QPoint>
#include <QRect>
#include <QSize>

// Porte de Geometry.cs. Os retangulos seguem a convencao do .NET (Right = X + Width, exclusivo),
// por isso o codigo usa x()+width() e nao QRect::right().
namespace Geometry {

constexpr int SlotSize = 34;
constexpr int SlotPitch = 36;

enum class AlignKind { Left, CenterH, Right, Top, MiddleV, Bottom };

inline int right(const QRect &r) { return r.x() + r.width(); }
inline int bottom(const QRect &r) { return r.y() + r.height(); }

QRect fit(QSize source, const QRect &area);
QList<QRect> align(const QList<QRect> &rects, AlignKind kind);
QList<QRect> distribute(const QList<QRect> &rects, bool horizontal);
// Devolve o deslocamento a aplicar; as guias (x das verticais, y das horizontais) sao preenchidas se nao forem nulas.
QPoint snapToEdges(const QRect &moving, const QList<QRect> &others, int threshold, QList<int> *verticalGuides, QList<int> *horizontalGuides);
QRect square(QPoint anchor, QPoint end, QSize size);
QRect slotBlock(QPoint anchor, QPoint end, QSize size, bool square);
int snapToSlots(int length, int max);
QPoint snapToGrid(QPoint location, int cell);
QRect clampInside(const QRect &rect, QSize bounds);
// Mantem a overlay inteira dentro da area util de um monitor conectado (a area vem de fora: o nucleo nao conhece telas).
QRect restore(const QRect &requested, const QRect &screenArea);

} // namespace Geometry
