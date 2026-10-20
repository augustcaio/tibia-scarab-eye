#include "EditorModel.h"
#include <QUuid>
#include <algorithm>
#include <cmath>

bool EditorSnapshot::sameAs(const EditorSnapshot &o) const {
    if (areas.size() != o.areas.size()) return false;
    for (int i = 0; i < areas.size(); i++) if (!areas[i].sameAs(o.areas[i])) return false;
    return true;
}

void EditorHistory::push(const EditorSnapshot &before, const EditorSnapshot &after) {
    if (before.sameAs(after)) return;
    undo_.append({before, after});
    if (undo_.size() > Limit) undo_.removeFirst();
    redo_.clear();
}
EditorSnapshot EditorHistory::undo() { Entry e = undo_.takeLast(); redo_.append(e); return e.before; }
EditorSnapshot EditorHistory::redo() { Entry e = redo_.takeLast(); undo_.append(e); return e.after; }

EditorModel::EditorModel(QList<RegionSpec> areas, QSize source, QPoint windowOrigin, QObject *parent)
    : QObject(parent), areas_(std::move(areas)), source_(source), origin_(windowOrigin) {
    for (RegionSpec &s : areas_) { ensureIdentity(s); keepInside(s); }
}

void EditorModel::ensureIdentity(RegionSpec &s) {
    if (s.obsId.isEmpty()) s.obsId = QUuid::createUuid().toString(QUuid::Id128);
    if (s.obsTitle.isEmpty()) s.obsTitle = QString::fromUtf8("Tibia Scarab Eye OBS • ") + s.name + QString::fromUtf8(" • ") + s.obsId;
}

void EditorModel::setSource(QSize size, QPoint windowOrigin) {
    // As areas guardam coordenadas de tela: se a janela andou, o lugar delas no quadro anda junto.
    if (size == source_ && windowOrigin == origin_) return;
    source_ = size; origin_ = windowOrigin;
    for (RegionSpec &s : areas_) keepInside(s);
    emit viewChanged();
}

QRect EditorModel::rectOf(const RegionSpec &s) const {
    return QRect(s.left - origin_.x(), s.top - origin_.y(), s.width + 2 * Border, s.height + 2 * Border);
}

void EditorModel::setRect(RegionSpec &s, const QRect &outer) {
    s.left = origin_.x() + outer.x(); s.top = origin_.y() + outer.y();
    s.width = outer.width() - 2 * Border; s.height = outer.height() - 2 * Border;
}

void EditorModel::keepInside(RegionSpec &s) {
    const QRect rect = rectOf(s), inside = Geometry::clampInside(rect, source_);
    if (inside != rect) setRect(s, inside);
}

void EditorModel::place(const QString &id, const QRect &outer) {
    if (RegionSpec *s = findMutable(id)) setRect(*s, Geometry::clampInside(outer, source_));
}

const RegionSpec *EditorModel::find(const QString &id) const {
    for (const RegionSpec &s : areas_) if (s.obsId == id) return &s;
    return nullptr;
}
RegionSpec *EditorModel::findMutable(const QString &id) {
    for (RegionSpec &s : areas_) if (s.obsId == id) return &s;
    return nullptr;
}
int EditorModel::indexOfId(const QString &id) const {
    for (int i = 0; i < areas_.size(); i++) if (areas_[i].obsId == id) return i;
    return -1;
}

QString EditorModel::itemAt(QPoint p) const {
    for (int i = areas_.size() - 1; i >= 0; i--) if (rectOf(areas_[i]).contains(p)) return areas_[i].obsId;
    return {};
}

QStringList EditorModel::movable() const {
    QStringList list;
    for (const QString &id : selection_) if (const RegionSpec *s = find(id); s && !s->locked) list << id;
    return list;
}

void EditorModel::setSelection(const QStringList &ids, const QString &primary) {
    selection_.clear();
    for (const RegionSpec &s : areas_) if (ids.contains(s.obsId)) selection_ << s.obsId; // na ordem das camadas
    primary_ = (!primary.isEmpty() && selection_.contains(primary)) ? primary : (selection_.isEmpty() ? QString() : selection_.last());
    emit viewChanged();
}
void EditorModel::setSelectionSilently(const QStringList &ids, const QString &primary) { setSelection(ids, primary); }
void EditorModel::selectAll() {
    QStringList all;
    for (const RegionSpec &s : areas_) all << s.obsId;
    setSelection(all, primary_);
}

// ---------------------------------------------------------------- historico
void EditorModel::commit(const EditorSnapshot &before) {
    const EditorSnapshot after = snapshot();
    if (before.sameAs(after)) return;
    history_.push(before, after);
    emit changed();
}

void EditorModel::undo() { if (history_.canUndo()) restore(history_.undo()); }
void EditorModel::redo() { if (history_.canRedo()) restore(history_.redo()); }

// Leva as areas ao estado guardado. Refazer uma criacao ou desfazer uma remocao devolve as areas e as deixa selecionadas.
void EditorModel::restore(const EditorSnapshot &state) {
    const QStringList ids = selection_;
    const QString oldPrimary = primary_;
    QStringList recreated;
    for (const RegionSpec &s : state.areas) if (indexOfId(s.obsId) < 0) recreated << s.obsId;
    areas_ = state.areas;
    if (!recreated.isEmpty()) setSelection(recreated, recreated.last());
    else setSelection(ids, oldPrimary);
    emit changed();
}

// ---------------------------------------------------------------- mover
bool EditorModel::beginMove(QPoint at) {
    moveStarts_.clear();
    for (const QString &id : movable()) moveStarts_.insert(id, rectOf(*find(id)));
    if (primary_.isEmpty() || !moveStarts_.contains(primary_)) return false; // camada travada: so seleciona
    gestureBefore_ = snapshot();
    moveUnion_ = QRect();
    bool first = true;
    for (const QRect &r : std::as_const(moveStarts_)) {
        if (first) { moveUnion_ = r; first = false; continue; }
        moveUnion_ = QRect(QPoint(std::min(moveUnion_.x(), r.x()), std::min(moveUnion_.y(), r.y())),
                           QPoint(std::max(Geometry::right(moveUnion_), Geometry::right(r)) - 1, std::max(Geometry::bottom(moveUnion_), Geometry::bottom(r)) - 1));
    }
    const QRect start = moveStarts_.value(primary_);
    grabOffset_ = QPoint(at.x() - start.x(), at.y() - start.y());
    moving_ = true;
    return true;
}

// Move o grupo pelo mesmo deslocamento: encaixa o canto do retangulo do grupo na grade, depois nas bordas e centros das outras
// areas (guias). Sem 'snap' (Alt) nenhum dos dois encaixes vale.
void EditorModel::moveTo(QPoint at, bool snap, int guideThreshold) {
    if (!moving_) return;
    const QPoint target(at.x() - grabOffset_.x(), at.y() - grabOffset_.y());
    const QPoint origin = moveStarts_.value(primary_).topLeft();
    QPoint delta(target.x() - origin.x(), target.y() - origin.y());
    QRect moved = moveUnion_.translated(delta);
    clearGuides();
    if (snap) {
        const QPoint snapped = Geometry::snapToGrid(moved.topLeft(), CellPixels);
        delta += snapped - moved.topLeft();
        moved.moveTopLeft(snapped);
        QList<QRect> others;
        for (const RegionSpec &s : areas_) if (!isSelected(s.obsId) && !s.hidden) others << rectOf(s);
        delta += Geometry::snapToEdges(moved, others, std::max(2, guideThreshold), &vGuides_, &hGuides_);
    }
    const int dx = std::max(-moveUnion_.x(), std::min(source_.width() - Geometry::right(moveUnion_), delta.x()));
    const int dy = std::max(-moveUnion_.y(), std::min(source_.height() - Geometry::bottom(moveUnion_), delta.y()));
    for (auto it = moveStarts_.cbegin(); it != moveStarts_.cend(); ++it)
        place(it.key(), QRect(it.value().x() + dx, it.value().y() + dy, it.value().width(), it.value().height()));
    emit viewChanged();
}

void EditorModel::endMove() {
    if (!moving_) return;
    moving_ = false;
    clearGuides();
    commit(gestureBefore_);
    emit viewChanged();
}

// ---------------------------------------------------------------- operacoes
QString EditorModel::uniqueName(const QString &wanted) const {
    auto taken = [this](const QString &n) { for (const RegionSpec &s : areas_) if (s.name == n) return true; return false; };
    QString candidate = wanted;
    for (int n = 2; taken(candidate); n++) candidate = QString("%1 %2").arg(wanted).arg(n);
    return candidate;
}

// Nova area: o recorte e o retangulo desenhado, em tamanho real (1:1); a overlay nasce ao lado do recorte.
QString EditorModel::createArea(const QRect &crop) {
    if (areas_.size() >= MaxAreas || crop.width() < 1 || crop.height() < 1) return {};
    QString id;
    mutate([&] {
        RegionSpec s;
        s.name = uniqueName(QString::fromUtf8("Área %1").arg(areas_.size() + 1));
        s.x = double(crop.x()) / source_.width(); s.y = double(crop.y()) / source_.height();
        s.w = double(crop.width()) / source_.width(); s.h = double(crop.height()) / source_.height();
        s.width = std::max(32, crop.width()); s.height = std::max(20, crop.height());
        s.opacity = 100;
        const QSize size(s.width + 2 * Border, s.height + 2 * Border);
        const int x = Geometry::right(crop) + DefaultLeftover + size.width() <= source_.width() ? Geometry::right(crop) + DefaultLeftover : crop.x() - DefaultLeftover - size.width();
        setRect(s, Geometry::clampInside(QRect(QPoint(x, crop.y()), size), source_));
        ensureIdentity(s);
        keepInside(s);
        id = s.obsId;
        areas_.append(s);
    });
    setSelection({id}, id);
    return id;
}

void EditorModel::removeSelected() {
    const QStringList doomed = movable();
    if (doomed.isEmpty()) return;
    QStringList survivors = selection_;
    for (const QString &id : doomed) survivors.removeAll(id);
    mutate([&] { areas_.removeIf([&](const RegionSpec &s) { return doomed.contains(s.obsId); }); });
    setSelection(survivors, QString());
}

void EditorModel::duplicateSelected() {
    if (selection_.isEmpty()) return;
    QStringList copies;
    mutate([&] {
        for (const QString &id : QStringList(selection_)) {
            if (areas_.size() >= MaxAreas) break;
            RegionSpec s = *find(id);
            s.obsId.clear(); s.obsTitle.clear(); s.locked = false;
            s.name = uniqueName(s.name + QString::fromUtf8(" cópia"));
            s.left += CellPixels; s.top += CellPixels;
            ensureIdentity(s);
            keepInside(s);
            copies << s.obsId;
            areas_.append(s);
        }
    });
    setSelection(copies, QString());
}

void EditorModel::align(Geometry::AlignKind kind) {
    const QStringList chosen = movable();
    if (chosen.size() < 2) return;
    mutate([&] {
        QList<QRect> rects;
        for (const QString &id : chosen) rects << rectOf(*find(id));
        const QList<QRect> aligned = Geometry::align(rects, kind);
        for (int i = 0; i < chosen.size(); i++) place(chosen[i], aligned[i]);
    });
    emit viewChanged();
}

void EditorModel::distribute(bool horizontal) {
    const QStringList chosen = movable();
    if (chosen.size() < 3) return;
    mutate([&] {
        QList<QRect> rects;
        for (const QString &id : chosen) rects << rectOf(*find(id));
        const QList<QRect> spread = Geometry::distribute(rects, horizontal);
        for (int i = 0; i < chosen.size(); i++) place(chosen[i], spread[i]);
    });
    emit viewChanged();
}

// Sobe ou desce as areas selecionadas um passo na ordem das camadas, sem atravessar outra selecionada.
void EditorModel::moveLayers(bool up) {
    if (selection_.isEmpty()) return;
    const QStringList ids = selection_;
    const QString primary = primary_;
    mutate([&] {
        auto chosen = [&](const RegionSpec &s) { return ids.contains(s.obsId); };
        if (up) { for (int i = areas_.size() - 2; i >= 0; i--) if (chosen(areas_[i]) && !chosen(areas_[i + 1])) areas_.swapItemsAt(i, i + 1); }
        else { for (int i = 1; i < areas_.size(); i++) if (chosen(areas_[i]) && !chosen(areas_[i - 1])) areas_.swapItemsAt(i, i - 1); }
    });
    setSelection(ids, primary);
}

void EditorModel::toggleHidden(const QString &id) {
    // O ponteiro so pode ser pego depois do instantaneo: QList e copy-on-write e o ponteiro antigo escreveria no estado guardado.
    mutate([&] { if (RegionSpec *s = findMutable(id)) s->hidden = !s->hidden; });
    emit viewChanged();
}
void EditorModel::toggleLocked(const QString &id) {
    mutate([&] { if (RegionSpec *s = findMutable(id)) s->locked = !s->locked; });
    emit viewChanged();
}

void EditorModel::nudge(int dx, int dy, bool pixelStep) {
    const int step = pixelStep ? 1 : CellPixels;
    const QStringList chosen = movable();
    if (chosen.isEmpty()) return;
    mutate([&] {
        for (const QString &id : chosen) { const QRect r = rectOf(*find(id)); place(id, QRect(r.x() + dx * step, r.y() + dy * step, r.width(), r.height())); }
    });
    emit viewChanged();
}

void EditorModel::nudgeCrop(int dx, int dy, bool bigStep) {
    if (selection_.size() != 1) return;
    const int step = bigStep ? 10 : 1;
    const QRect c = cropOf(*find(primary_));
    applyCrop(QRect(c.x() + dx * step, c.y() + dy * step, c.width(), c.height()));
}

void EditorModel::applyCrop(QRect crop) {
    if (selection_.size() != 1) return;
    const int w = std::max(1, std::min(crop.width(), source_.width())), h = std::max(1, std::min(crop.height(), source_.height()));
    crop = QRect(std::max(0, std::min(crop.x(), source_.width() - w)), std::max(0, std::min(crop.y(), source_.height() - h)), w, h);
    mutate([&] {
        RegionSpec &s = *findMutable(primary_);
        s.x = double(crop.x()) / source_.width(); s.y = double(crop.y()) / source_.height();
        s.w = double(crop.width()) / source_.width(); s.h = double(crop.height()) / source_.height();
        // A overlay segue a proporcao do novo recorte, mantendo a largura.
        s.height = std::max(20, std::min(3000, int(std::nearbyint(double(s.width) * crop.height() / crop.width()))));
        keepInside(s);
    });
    emit viewChanged();
}

double EditorModel::scaleOf(const RegionSpec &s) const { return double(s.width) / std::max(1, cropOf(s).width()); }

void EditorModel::applySize(double factor) {
    if (selection_.isEmpty()) return;
    mutate([&] {
        for (const QString &id : selection_) {
            RegionSpec &s = *findMutable(id);
            const QRect crop = cropOf(s);
            s.width = std::max(32, std::min(4000, int(crop.width() * factor)));
            s.height = std::max(20, std::min(3000, int(crop.height() * factor)));
            keepInside(s);
        }
    });
    emit viewChanged();
}

void EditorModel::applyOpacity(int value) {
    if (selection_.isEmpty()) return;
    mutate([&] { for (const QString &id : selection_) findMutable(id)->opacity = std::max(20, std::min(100, value)); });
}

void EditorModel::setName(const QString &name) {
    const QString text = name.trimmed();
    if (selection_.size() != 1 || text.isEmpty()) return;
    findMutable(primary_)->name = text;
    emit viewChanged();
}
void EditorModel::commitRename() {
    if (!renaming_) return;
    renaming_ = false;
    commit(renameBefore_);
}
