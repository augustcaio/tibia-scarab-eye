#include "EditorCanvas.h"
#include "Geometry.h"
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <cmath>

namespace {
const QColor SourceColor(0, 210, 255), LockedColor(150, 200, 255), HiddenColor(150, 150, 142), GuideColor(255, 70, 160), Gold(0xd4, 0xa8, 0x40);

void outline(QPainter &p, const QRect &r, const QColor &color, int width, int shadowWidth, Qt::PenStyle style) {
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(Qt::black, shadowWidth));
    p.drawRect(r);
    p.setPen(QPen(color, width, style));
    p.drawRect(r);
}
}

constexpr double EditorCanvas::ZoomLevels[4];

EditorCanvas::EditorCanvas(EditorModel *model, QWidget *parent) : QWidget(parent), model_(model) {
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(400, 300);
    connect(model_, &EditorModel::viewChanged, this, qOverload<>(&QWidget::update));
    connect(model_, &EditorModel::changed, this, qOverload<>(&QWidget::update));
}

void EditorCanvas::setFrame(const QImage &frame) {
    const bool sizeChanged = frame.size() != frame_.size();
    frame_ = frame;
    if (sizeChanged && !frame.isNull()) {
        viewport_ = QRect(QPoint(0, 0), frame.size());
        zoomIndex_ = 0;
        emit zoomIndexChanged(0);
    }
    updateView();
}

void EditorCanvas::updateView() {
    if (frame_.isNull()) { preview_ = QRect(); update(); return; }
    if (viewport_.isEmpty()) viewport_ = QRect(QPoint(0, 0), frame_.size());
    preview_ = Geometry::fit(viewport_.size(), rect());
    update();
}

void EditorCanvas::resizeEvent(QResizeEvent *) { updateView(); }

QRect EditorCanvas::toView(const QRect &r) const {
    const double s = viewScale();
    auto px = [&](int v, int origin, int offset) { return offset + int(std::nearbyint((v - origin) * s)); };
    return QRect(QPoint(px(r.x(), viewport_.x(), preview_.x()), px(r.y(), viewport_.y(), preview_.y())),
                 QPoint(px(Geometry::right(r), viewport_.x(), preview_.x()) - 1, px(Geometry::bottom(r), viewport_.y(), preview_.y()) - 1));
}

QPoint EditorCanvas::toSource(QPoint p) const {
    const double s = viewScale();
    const int x = viewport_.x() + int(std::nearbyint((p.x() - preview_.x()) / s)), y = viewport_.y() + int(std::nearbyint((p.y() - preview_.y()) / s));
    return QPoint(std::max(viewport_.x(), std::min(Geometry::right(viewport_), x)), std::max(viewport_.y(), std::min(Geometry::bottom(viewport_), y)));
}

void EditorCanvas::setZoomIndex(int index, QPoint anchor) {
    index = std::max(0, std::min(3, index));
    if (frame_.isNull() || gesture_ != Gesture::None) return;
    if (index == zoomIndex_) { emit zoomIndexChanged(index); return; }
    if (anchor.x() < 0) anchor = preview_.center();
    const QPoint pixel = toSource(anchor);
    const double fx = double(anchor.x() - preview_.x()) / preview_.width(), fy = double(anchor.y() - preview_.y()) / preview_.height();
    const double factor = ZoomLevels[index];
    const int w = std::max(1, int(std::nearbyint(frame_.width() / factor))), h = std::max(1, int(std::nearbyint(frame_.height() / factor)));
    viewport_ = QRect(std::max(0, std::min(frame_.width() - w, pixel.x() - int(std::nearbyint(fx * w)))),
                      std::max(0, std::min(frame_.height() - h, pixel.y() - int(std::nearbyint(fy * h)))), w, h);
    zoomIndex_ = index;
    emit zoomIndexChanged(index);
    updateView();
}

// A miniatura da area segue o mesmo encaixe que a overlay usa na tela, dentro da borda dela, e e cortada ao que cabe na previa.
void EditorCanvas::drawItem(QPainter &p, const RegionSpec &s) {
    if (s.hidden) return;
    const QRect view = toView(model_->rectOf(s)), crop = model_->cropOf(s);
    const int border = std::max(1, int(std::nearbyint(EditorModel::Border * viewScale())));
    const QRect dest = Geometry::fit(crop.size(), view.adjusted(border, border, -border, -border));
    const QRect visible = dest.intersected(preview_);
    if (dest.isEmpty() || visible.width() < 1 || visible.height() < 1) return;
    const double sx = double(crop.width()) / dest.width(), sy = double(crop.height()) / dest.height();
    const QRect src(QPoint(crop.x() + int(std::nearbyint((visible.x() - dest.x()) * sx)), crop.y() + int(std::nearbyint((visible.y() - dest.y()) * sy))),
                    QSize(std::max(1, int(std::nearbyint(visible.width() * sx))), std::max(1, int(std::nearbyint(visible.height() * sy)))));
    p.drawImage(visible, frame_, src);
}

void EditorCanvas::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.fillRect(rect(), QColor(24, 24, 22));
    if (frame_.isNull()) {
        p.setPen(QColor(200, 200, 190));
        p.drawText(rect(), Qt::AlignCenter, tr("Sem imagem do jogo. Abra o Tibia e escolha a janela para a captura."));
        return;
    }
    p.drawImage(preview_, frame_, viewport_);
    p.setClipRect(preview_);
    for (const RegionSpec &s : model_->areas()) drawItem(p, s);

    auto mark = [&](const RegionSpec &s) {
        const bool selected = model_->isSelected(s.obsId);
        const QColor color = selected ? Gold : s.hidden ? HiddenColor : s.locked ? LockedColor : QColor(Qt::white);
        outline(p, toView(model_->rectOf(s)), color, selected ? 3 : 2, selected ? 5 : 4, s.hidden ? Qt::DotLine : Qt::SolidLine);
    };
    for (const RegionSpec &s : model_->areas()) if (!model_->isSelected(s.obsId)) mark(s);
    for (const RegionSpec &s : model_->areas()) if (model_->isSelected(s.obsId)) mark(s);
    for (const QString &id : model_->selection()) if (const RegionSpec *s = model_->find(id)) outline(p, toView(model_->cropOf(*s)), SourceColor, 2, 4, Qt::DashLine);

    p.setPen(QPen(GuideColor, 1));
    const double sc = viewScale();
    for (int x : model_->verticalGuides()) { const int vx = preview_.x() + int(std::nearbyint((x - viewport_.x()) * sc)); p.drawLine(vx, preview_.top(), vx, preview_.bottom()); }
    for (int y : model_->horizontalGuides()) { const int vy = preview_.y() + int(std::nearbyint((y - viewport_.y()) * sc)); p.drawLine(preview_.left(), vy, preview_.right(), vy); }
    if (!drawing_.isEmpty()) outline(p, toView(drawing_), Gold, 3, 5, Qt::SolidLine);
    if (!marquee_.isEmpty()) outline(p, toView(marquee_), Qt::white, 1, 3, Qt::DashLine);
}

void EditorCanvas::updateCursor(QPoint p) {
    const bool inside = preview_.contains(p);
    if (gesture_ == Gesture::Pan || (inside && spaceDown_)) setCursor(Qt::OpenHandCursor);
    else if (gesture_ == Gesture::Move || (gesture_ == Gesture::None && inside && !model_->itemAt(toSource(p)).isEmpty())) setCursor(Qt::SizeAllCursor);
    else if (inside || gesture_ == Gesture::Draw || gesture_ == Gesture::Marquee) setCursor(Qt::CrossCursor);
    else unsetCursor();
}

void EditorCanvas::mousePressEvent(QMouseEvent *e) { begin(e); }
void EditorCanvas::mouseMoveEvent(QMouseEvent *e) {
    continueGesture(e->position().toPoint());
    updateCursor(e->position().toPoint());
    emit pixelHovered(toSource(e->position().toPoint()), preview_.contains(e->position().toPoint()));
}
void EditorCanvas::mouseReleaseEvent(QMouseEvent *e) { end(e); }
void EditorCanvas::leaveEvent(QEvent *) { emit pixelHovered(QPoint(), false); }
void EditorCanvas::focusOutEvent(QFocusEvent *) { spaceDown_ = false; }

void EditorCanvas::begin(QMouseEvent *e) {
    const QPoint pos = e->position().toPoint();
    if (frame_.isNull() || gesture_ != Gesture::None || !preview_.contains(pos)) return;
    setFocus(); // as teclas (setas, Delete, Espaco) passam a valer para a previa
    if (spaceDown_ || e->button() == Qt::MiddleButton || e->button() == Qt::RightButton) {
        gesture_ = Gesture::Pan; panButton_ = e->button(); panStart_ = pos; panOrigin_ = viewport_.topLeft(); updateCursor(pos); return;
    }
    if (e->button() != Qt::LeftButton) return;
    const Qt::KeyboardModifiers mods = e->modifiers();
    const bool ctrl = mods & Qt::ControlModifier, shift = mods & Qt::ShiftModifier;
    const QString hit = model_->itemAt(toSource(pos));
    if (!hit.isEmpty()) {
        QStringList chosen = model_->selection();
        if (ctrl) { if (!chosen.removeOne(hit)) chosen << hit; model_->setSelection(chosen, hit); return; }
        if (shift) { if (!chosen.contains(hit)) chosen << hit; model_->setSelection(chosen, hit); }
        else if (!model_->isSelected(hit)) model_->setSelection({hit}, hit);
        else model_->setSelection(model_->selection(), hit);
        if (model_->beginMove(toSource(pos))) gesture_ = Gesture::Move;
    } else if (shift) {
        gesture_ = Gesture::Marquee; marqueeAnchor_ = toSource(pos); marquee_ = QRect(); marqueeBase_ = model_->selection();
    } else {
        model_->setSelection({}, QString());
        gesture_ = Gesture::Draw; drawAnchor_ = toSource(pos); drawing_ = QRect();
    }
    updateCursor(pos);
}

void EditorCanvas::continueGesture(QPoint p) {
    if (gesture_ == Gesture::Pan) {
        const double s = viewScale();
        viewport_.moveTopLeft(QPoint(std::max(0, std::min(frame_.width() - viewport_.width(), panOrigin_.x() - int(std::nearbyint((p.x() - panStart_.x()) / s)))),
                                     std::max(0, std::min(frame_.height() - viewport_.height(), panOrigin_.y() - int(std::nearbyint((p.y() - panStart_.y()) / s))))));
        updateView();
    } else if (gesture_ == Gesture::Move) {
        const bool snap = !(QGuiApplication::keyboardModifiers() & Qt::AltModifier);
        model_->moveTo(toSource(p), snap, int(std::nearbyint(GuidePixels / viewScale())));
    } else if (gesture_ == Gesture::Draw) {
        const QPoint end = toSource(p);
        const QSize size = frame_.size();
        if (slotSnap_) drawing_ = Geometry::slotBlock(drawAnchor_, end, size, squareOnly_);
        else if (squareOnly_) drawing_ = Geometry::square(drawAnchor_, end, size);
        else {
            const QPoint a(std::min(drawAnchor_.x(), end.x()), std::min(drawAnchor_.y(), end.y())), b(std::max(drawAnchor_.x(), end.x()), std::max(drawAnchor_.y(), end.y()));
            drawing_ = QRect(a, QSize(b.x() - a.x(), b.y() - a.y()));
        }
        update();
    } else if (gesture_ == Gesture::Marquee) {
        const QPoint end = toSource(p);
        const QPoint a(std::min(marqueeAnchor_.x(), end.x()), std::min(marqueeAnchor_.y(), end.y())), b(std::max(marqueeAnchor_.x(), end.x()), std::max(marqueeAnchor_.y(), end.y()));
        marquee_ = QRect(a, QSize(b.x() - a.x(), b.y() - a.y()));
        QStringList chosen;
        for (const RegionSpec &s : model_->areas())
            if (marqueeBase_.contains(s.obsId) || (!marquee_.isEmpty() && marquee_.intersects(model_->rectOf(s)))) chosen << s.obsId;
        model_->setSelection(chosen, chosen.isEmpty() ? QString() : chosen.last());
    }
}

void EditorCanvas::end(QMouseEvent *e) {
    if (gesture_ == Gesture::None) return;
    const QPoint pos = e->position().toPoint();
    if (gesture_ == Gesture::Pan) { if (e->button() != panButton_) return; continueGesture(pos); }
    else if (e->button() != Qt::LeftButton) return;
    else {
        continueGesture(pos);
        if (gesture_ == Gesture::Move) model_->endMove();
        else if (gesture_ == Gesture::Draw && !drawing_.isEmpty()) { const QRect r = drawing_; drawing_ = QRect(); model_->createArea(r); }
    }
    gesture_ = Gesture::None; drawing_ = QRect(); marquee_ = QRect();
    model_->clearGuides();
    updateCursor(pos);
    update();
}

void EditorCanvas::wheelEvent(QWheelEvent *e) {
    if (frame_.isNull() || !preview_.contains(e->position().toPoint()) || gesture_ != Gesture::None || e->angleDelta().y() == 0) return;
    setZoomIndex(zoomIndex_ + (e->angleDelta().y() > 0 ? 1 : -1), e->position().toPoint());
    updateCursor(e->position().toPoint());
}

void EditorCanvas::keyPressEvent(QKeyEvent *e) { if (!handleKeyPress(e)) QWidget::keyPressEvent(e); }
void EditorCanvas::keyReleaseEvent(QKeyEvent *e) { if (!handleKeyRelease(e)) QWidget::keyReleaseEvent(e); }

bool EditorCanvas::handleKeyPress(QKeyEvent *e) {
    const Qt::KeyboardModifiers m = e->modifiers();
    const bool ctrl = m & Qt::ControlModifier, shift = m & Qt::ShiftModifier, alt = m & Qt::AltModifier;
    if (ctrl) {
        switch (e->key()) {
        case Qt::Key_Z: if (shift) model_->redo(); else model_->undo(); return true;
        case Qt::Key_Y: model_->redo(); return true;
        case Qt::Key_A: model_->selectAll(); return true;
        case Qt::Key_D: model_->duplicateSelected(); return true;
        default: return false;
        }
    }
    if (e->key() == Qt::Key_Space) { if (!e->isAutoRepeat()) { spaceDown_ = true; updateCursor(mapFromGlobal(QCursor::pos())); } return true; }
    if (e->key() == Qt::Key_Delete) { if (model_->selection().isEmpty()) return false; model_->removeSelected(); return true; }
    int dx = 0, dy = 0;
    switch (e->key()) {
    case Qt::Key_Left: dx = -1; break;
    case Qt::Key_Right: dx = 1; break;
    case Qt::Key_Up: dy = -1; break;
    case Qt::Key_Down: dy = 1; break;
    default: return false;
    }
    if (model_->selection().isEmpty()) return false;
    if (alt) model_->nudgeCrop(dx, dy, shift);
    else model_->nudge(dx, dy, shift);
    return true;
}

bool EditorCanvas::handleKeyRelease(QKeyEvent *e) {
    if (e->key() == Qt::Key_Space && !e->isAutoRepeat()) { spaceDown_ = false; updateCursor(mapFromGlobal(QCursor::pos())); return true; }
    return false;
}
