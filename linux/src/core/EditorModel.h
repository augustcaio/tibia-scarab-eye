#pragma once
#include "Geometry.h"
#include "RegionSpec.h"
#include <QHash>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QStringList>

// Estado completo das areas (copia de cada RegionSpec, na ordem das camadas). Cada passo de desfazer guarda um antes e um depois,
// entao criar, mover, editar recorte, reordenar, travar e apagar usam o mesmo mecanismo (porte de EditorHistory.cs).
struct EditorSnapshot {
    QList<RegionSpec> areas;
    bool sameAs(const EditorSnapshot &o) const;
};

class EditorHistory {
public:
    static constexpr int Limit = 100;
    bool canUndo() const { return !undo_.isEmpty(); }
    bool canRedo() const { return !redo_.isEmpty(); }
    void push(const EditorSnapshot &before, const EditorSnapshot &after);
    EditorSnapshot undo();
    EditorSnapshot redo();

private:
    struct Entry { EditorSnapshot before, after; };
    QList<Entry> undo_, redo_;
};

// A logica do editor de areas, sem janela (porte do que estava em AreaEditor.cs). As areas vivem no espaco da janela do jogo
// (pixels do quadro capturado); spec.left/top sao coordenadas de tela = origem da janela + posicao no quadro.
// A lista 'areas()' vai de baixo para cima (a ultima fica por cima, como as camadas).
class EditorModel : public QObject {
    Q_OBJECT
public:
    static constexpr int CellPixels = 8, MaxAreas = 30, Border = 3;
    static constexpr int DefaultLeftover = 8;

    EditorModel(QList<RegionSpec> areas, QSize source, QPoint windowOrigin, QObject *parent = nullptr);

    const QList<RegionSpec> &areas() const { return areas_; }
    QSize sourceSize() const { return source_; }
    // A janela do jogo mudou de tamanho ou de lugar: as areas ficam no mesmo ponto da tela e seguem dentro do quadro.
    void setSource(QSize size, QPoint windowOrigin);

    // Geometria
    QRect rectOf(const RegionSpec &s) const; // retangulo da overlay (com borda) no espaco da janela
    QRect cropOf(const RegionSpec &s) const { return s.crop(source_); }
    const RegionSpec *find(const QString &id) const;
    QString itemAt(QPoint sourcePoint) const; // a de cima primeiro; vazio se nao ha

    // Selecao
    const QStringList &selection() const { return selection_; }
    QString primary() const { return primary_; }
    bool isSelected(const QString &id) const { return selection_.contains(id); }
    QStringList movable() const; // selecionadas e nao travadas
    void setSelection(const QStringList &ids, const QString &primary = QString());
    void selectAll();
    void setSelectionSilently(const QStringList &ids, const QString &primary); // para o retangulo de selecao (Shift + arrastar)

    // Gesto de mover (arrastar uma area ou o grupo)
    bool beginMove(QPoint at);
    void moveTo(QPoint at, bool snap, int guideThreshold);
    void endMove();
    const QList<int> &verticalGuides() const { return vGuides_; }
    const QList<int> &horizontalGuides() const { return hGuides_; }
    void clearGuides() { vGuides_.clear(); hGuides_.clear(); }

    // Operacoes (cada uma vira um passo de desfazer)
    QString createArea(const QRect &crop); // vazio se passou do limite
    void removeSelected();
    void duplicateSelected();
    void align(Geometry::AlignKind kind);
    void distribute(bool horizontal);
    void moveLayers(bool up);
    void toggleHidden(const QString &id);
    void toggleLocked(const QString &id);
    void nudge(int dx, int dy, bool pixelStep);
    void nudgeCrop(int dx, int dy, bool bigStep);
    void applyCrop(QRect crop);
    void applySize(double factor);
    double scaleOf(const RegionSpec &s) const; // tamanho da overlay em relacao ao recorte
    void applyOpacity(int value);
    // Renomear atualiza na hora; o passo de desfazer fecha em commitRename().
    void beginRename() { renameBefore_ = snapshot(); renaming_ = true; }
    void setName(const QString &name);
    void commitRename();

    // Desfazer
    bool canUndo() const { return history_.canUndo(); }
    bool canRedo() const { return history_.canRedo(); }
    void undo();
    void redo();
    EditorSnapshot snapshot() const { return {areas_}; }
    void commit(const EditorSnapshot &before);

signals:
    void changed();          // algo mudou nas areas (para salvar)
    void viewChanged();      // so a selecao/guias mudaram (para redesenhar)

private:
    RegionSpec *findMutable(const QString &id);
    template <class F> void mutate(F action) { const EditorSnapshot before = snapshot(); action(); commit(before); }
    void setRect(RegionSpec &s, const QRect &outer);
    void place(const QString &id, const QRect &outer);
    void keepInside(RegionSpec &s);
    void ensureIdentity(RegionSpec &s);
    QString uniqueName(const QString &wanted) const;
    void restore(const EditorSnapshot &snapshot);
    int indexOfId(const QString &id) const;

    QList<RegionSpec> areas_;
    QSize source_;
    QPoint origin_;
    QStringList selection_;
    QString primary_;
    EditorHistory history_;
    QHash<QString, QRect> moveStarts_;
    QRect moveUnion_;
    QPoint grabOffset_;
    EditorSnapshot gestureBefore_, renameBefore_;
    bool moving_ = false, renaming_ = false;
    QList<int> vGuides_, hGuides_;
};
