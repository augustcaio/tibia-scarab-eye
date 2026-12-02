#include "StoneWidgets.h"
#include <QFocusEvent>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPolygon>
#include <cmath>

// ---------------------------------------------------------------- StoneButton
StoneButton::StoneButton(const QString &text, bool primary, QWidget *parent) : QPushButton(text, parent), primary_(primary) {
    setCursor(Qt::PointingHandCursor);
    setFont(Theme::font(9));
    setAutoDefault(false);
}

static bool fromKeyboard(Qt::FocusReason r) { return r == Qt::TabFocusReason || r == Qt::BacktabFocusReason || r == Qt::ShortcutFocusReason; }

void StoneButton::focusInEvent(QFocusEvent *e) { keyboardFocus_ = fromKeyboard(e->reason()); QPushButton::focusInEvent(e); }
void AlertSwitch::focusInEvent(QFocusEvent *e) { keyboardFocus_ = fromKeyboard(e->reason()); QWidget::focusInEvent(e); update(); }

QSize StoneButton::sizeHint() const {
    return QSize(fontMetrics().horizontalAdvance(text()) + 28, 30);
}

void StoneButton::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.fillRect(rect(), hover_ && isEnabled() ? Theme::Hover : Theme::Surface);
    Theme::stoneFrame(p, rect());
    p.setPen(isEnabled() ? (primary_ ? Theme::Gold : Theme::Ink) : Theme::Muted);
    p.setFont(font());
    p.drawText(rect(), Qt::AlignCenter, p.fontMetrics().elidedText(text(), Qt::ElideRight, width() - 8));
    if (hasFocus() && keyboardFocus_) {
        p.setPen(QPen(p.pen().color(), 1, Qt::DotLine));
        p.setBrush(Qt::NoBrush);
        p.drawRect(QRect(5, 5, width() - 11, height() - 11));
    }
}

// ---------------------------------------------------------------- CaptionButton
CaptionButton::CaptionButton(CaptionGlyph glyph, QWidget *parent) : QPushButton(parent), glyph_(glyph) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setFixedSize(30, 22);
}

void CaptionButton::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.fillRect(rect(), hover_ ? (glyph_ == CaptionGlyph::Close ? QColor(120, 45, 40) : Theme::Hover) : Theme::Surface);
    Theme::stoneFrame(p, rect());
    const int cx = width() / 2, cy = height() / 2, r = std::max(3, height() / 6);
    p.setPen(QPen(Theme::Ink, 2));
    if (glyph_ == CaptionGlyph::Minimize) p.drawLine(cx - r, cy + r / 2, cx + r, cy + r / 2);
    else { p.setRenderHint(QPainter::Antialiasing); p.drawLine(cx - r, cy - r, cx + r, cy + r); p.drawLine(cx - r, cy + r, cx + r, cy - r); }
}

// ---------------------------------------------------------------- TestButton
TestButton::TestButton(AlertKind kind, const QString &tip, QWidget *parent) : QPushButton(parent), kind_(kind) {
    setCursor(Qt::PointingHandCursor);
    setToolTip(tip);
    setAccessibleName(tip);
    setFixedSize(28, 28);
}

void TestButton::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.fillRect(rect(), hover_ ? Theme::Hover : Theme::Surface);
    Theme::stoneFrame(p, rect());
    p.setRenderHint(QPainter::Antialiasing);
    const int cx = width() / 2, cy = height() / 2, r = std::max(4, height() / 5);
    const QColor ink = isEnabled() ? Theme::Ink : Theme::Muted;
    if (kind_ == AlertKind::Equipped) {
        p.setPen(Qt::NoPen); p.setBrush(Theme::Gold);
        p.drawPolygon(QPolygon({QPoint(cx - r / 2, cy - r), QPoint(cx - r / 2, cy + r), QPoint(cx + r, cy)}));
    } else if (kind_ == AlertKind::Warning) {
        const double w = std::max(2.0, height() / 12.0);
        QPen pen(Theme::LampAmber, w, Qt::SolidLine, Qt::RoundCap);
        p.setPen(pen);
        p.drawLine(cx, cy - r, cx, cy + r / 4);
        p.setPen(Qt::NoPen); p.setBrush(Theme::LampAmber);
        p.drawEllipse(QRectF(cx - w / 2, cy + r / 2.0, w, w));
    } else {
        p.setPen(QPen(ink, 2));
        p.drawLine(cx - r, cy - r, cx + r, cy + r); p.drawLine(cx - r, cy + r, cx + r, cy - r);
    }
}

// ---------------------------------------------------------------- AlertSwitch
AlertSwitch::AlertSwitch(QWidget *parent) : QWidget(parent) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setFixedSize(58, 26);
}

void AlertSwitch::setChecked(bool on) {
    if (checked_ == on) return;
    checked_ = on;
    update();
    emit toggled(on);
}

void AlertSwitch::mouseReleaseEvent(QMouseEvent *e) { if (e->button() == Qt::LeftButton && rect().contains(e->position().toPoint())) setChecked(!checked_); }
void AlertSwitch::keyReleaseEvent(QKeyEvent *e) { if (e->key() == Qt::Key_Space) setChecked(!checked_); else QWidget::keyReleaseEvent(e); }

void AlertSwitch::paintEvent(QPaintEvent *) {
    QPainter p(this);
    const int w = width(), h = height();
    p.fillRect(rect(), checked_ ? QColor(70, 62, 34) : Theme::Plaque);
    // Trilho afundado: o inverso da moldura dos botoes (sombra em cima e a esquerda, brilho embaixo e a direita).
    p.setPen(Theme::BevelDark); p.drawLine(0, 0, w - 1, 0); p.drawLine(0, 0, 0, h - 1);
    p.setPen(QColor(106, 106, 100)); p.drawLine(0, h - 1, w - 1, h - 1); p.drawLine(w - 1, 0, w - 1, h - 1);
    const int gap = 3, knobWidth = w / 2 - gap;
    const QRect knob(checked_ ? w - gap - knobWidth : gap, gap, knobWidth, h - 2 * gap);
    p.fillRect(knob, hover_ ? Theme::Hover : Theme::Surface);
    Theme::stoneFrame(p, knob);
    const QRect label = checked_ ? QRect(gap, 0, w - knobWidth - 2 * gap, h) : QRect(knob.right() + 1, 0, w - knob.right() - 1 - gap, h);
    p.setFont(Theme::font(8, true));
    p.setPen(checked_ ? Theme::Gold : Theme::Muted);
    p.drawText(label, Qt::AlignCenter, checked_ ? "ON" : "OFF");
    if (hasFocus() && keyboardFocus_) { p.setPen(QPen(Theme::Ink, 1, Qt::DotLine)); p.setBrush(Qt::NoBrush); p.drawRect(QRect(2, 2, w - 5, h - 5)); }
}

// ---------------------------------------------------------------- StatusLamp
StatusLamp::StatusLamp(QWidget *parent) : QWidget(parent) { setFixedHeight(36); setFont(Theme::font(9)); }

void StatusLamp::set(LampState state, const QString &headline, const QString &detail) {
    if (state_ == state && headline_ == headline && detail_ == detail) return;
    state_ = state; headline_ = headline; detail_ = detail;
    update();
}

void StatusLamp::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRect plaque(0, 0, width() - 1, height() - 1);
    p.fillRect(plaque, Theme::Plaque);
    p.setPen(Theme::PlaqueEdge); p.setBrush(Qt::NoBrush); p.drawRect(plaque);
    const QRect lamp(14, height() / 2 - 7, 14, 14);
    const QColor color = state_ == LampState::Reading ? Theme::LampGreen : state_ == LampState::Minimized ? Theme::LampAmber : Theme::LampRed;
    QColor halo = color; halo.setAlpha(state_ == LampState::Reading ? 70 : 40);
    p.setPen(Qt::NoPen); p.setBrush(halo);
    p.drawEllipse(lamp.adjusted(-4, -4, 4, 4));
    QLinearGradient gradient(lamp.topLeft(), lamp.bottomLeft());
    gradient.setColorAt(0, Theme::mixed(color, Qt::white, 0.5));
    gradient.setColorAt(1, Theme::mixed(color, Qt::black, 0.1));
    p.setBrush(gradient);
    p.setPen(Theme::BevelDark);
    p.drawEllipse(lamp);
    const int left = lamp.right() + 14;
    QFont bold = font(); bold.setBold(true);
    p.setFont(bold);
    const int headWidth = p.fontMetrics().horizontalAdvance(headline_);
    p.setPen(Theme::Ink);
    p.drawText(QRect(left, 0, headWidth + 2, height()), Qt::AlignLeft | Qt::AlignVCenter, headline_);
    p.setFont(font());
    p.setPen(Theme::Muted);
    const int detailLeft = left + headWidth + 10, detailWidth = width() - detailLeft - 10;
    if (detailWidth > 0) p.drawText(QRect(detailLeft, 0, detailWidth, height()), Qt::AlignLeft | Qt::AlignVCenter, p.fontMetrics().elidedText(detail_, Qt::ElideRight, detailWidth));
}

// ---------------------------------------------------------------- AlertRow
AlertRow::AlertRow(const QString &title, const QImage &sprite, QWidget *parent) : AlertRow(title, sprite, QString(), parent) {}

AlertRow::AlertRow(const QString &title, const QImage &sprite, const QString &testTip, QWidget *parent) : QWidget(parent), sprite_(sprite), title_(title) {
    setFixedHeight(RowHeight);
    setFont(Theme::font(9));
    toggle_ = new AlertSwitch(this);
    toggle_->setAccessibleName(tr("Alerta de %1").arg(title));
    QList<std::pair<AlertKind, QString>> kinds{{AlertKind::Equipped, tr("Ouvir o alerta de equipado")}, {AlertKind::Warning, tr("Ouvir o aviso de 1:30 restantes")}, {AlertKind::Removed, tr("Ouvir o alerta de retirado")}};
    if (!testTip.isEmpty()) kinds = {{AlertKind::Equipped, testTip}};
    for (const auto &[kind, tip] : kinds) {
        tests_.append(new TestButton(kind, tip + " (" + title + ")", this));
        connect(tests_.back(), &QPushButton::clicked, this, [this, kind] { emit testRequested(kind); });
    }
    connect(toggle_, &AlertSwitch::toggled, this, qOverload<>(&QWidget::update));
}

void AlertRow::setDetail(const QString &detail) { if (detail_ != detail) { detail_ = detail; update(); } }

void AlertRow::resizeEvent(QResizeEvent *) {
    const int margin = 10;
    toggle_->move(width() - margin - toggle_->width(), (height() - toggle_->height()) / 2);
    // Os icones de teste ficam a esquerda do interruptor, na ordem equipado, aviso, retirado.
    int x = toggle_->x() - 12;
    for (int i = int(tests_.size()) - 1; i >= 0; i--) { x -= tests_[i]->width(); tests_[i]->move(x, (height() - tests_[i]->height()) / 2); x -= 4; }
}

void AlertRow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    const QRect plaque(0, 0, width() - 1, height() - 1);
    p.fillRect(plaque, Theme::Plaque);
    p.setPen(Theme::PlaqueEdge); p.setBrush(Qt::NoBrush); p.drawRect(plaque);

    const int pad = (height() - SlotSize) / 2, left = pad + 4;
    const QRect slot(left, pad, SlotSize, SlotSize);
    p.fillRect(slot, Theme::BevelDark);
    p.setPen(QColor(10, 10, 9)); p.drawLine(slot.left(), slot.top(), slot.right(), slot.top()); p.drawLine(slot.left(), slot.top(), slot.left(), slot.bottom());
    p.setPen(Theme::PlaqueEdge); p.drawLine(slot.left(), slot.bottom(), slot.right(), slot.bottom()); p.drawLine(slot.right(), slot.top(), slot.right(), slot.bottom());
    if (!sprite_.isNull()) {
        const QRect target(slot.left() + (slot.width() - SpriteSize) / 2, slot.top() + (slot.height() - SpriteSize) / 2, SpriteSize, SpriteSize);
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        p.setOpacity(toggle_->isChecked() ? 1.0 : 0.4); // desligado: o sprite aparece esmaecido
        p.drawImage(target, sprite_);
        p.setOpacity(1.0);
    }
    const int textLeft = slot.right() + 1 + 12, textRight = tests_[0]->x() - 10, textWidth = textRight - textLeft;
    if (textWidth <= 0) return;
    QFont bold = font(); bold.setBold(true);
    const QFontMetrics bm(bold), nm(font());
    const int lineHeight = bm.height(), gap = 2, top = (height() - (lineHeight + gap + nm.height())) / 2;
    p.setFont(bold);
    p.setPen(toggle_->isChecked() ? Theme::Ink : Theme::Muted);
    p.drawText(QRect(textLeft, top, textWidth, lineHeight), Qt::AlignLeft | Qt::AlignVCenter, bm.elidedText(title_, Qt::ElideRight, textWidth));
    p.setFont(font());
    p.setPen(Theme::Muted);
    p.drawText(QRect(textLeft, top + lineHeight + gap, textWidth, nm.height()), Qt::AlignLeft | Qt::AlignVCenter, nm.elidedText(detail_, Qt::ElideRight, textWidth));
}
