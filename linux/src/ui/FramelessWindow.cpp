#include "FramelessWindow.h"
#include <QMouseEvent>
#include <QPainter>
#include <QWindow>

FramelessWindow::FramelessWindow(QWidget *parent) : QWidget(parent, Qt::Window | Qt::FramelessWindowHint) {
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setFont(Theme::font(9));
    minimize_ = new CaptionButton(CaptionGlyph::Minimize, this);
    close_ = new CaptionButton(CaptionGlyph::Close, this);
    minimize_->setToolTip(tr("Minimizar"));
    close_->setToolTip(tr("Fechar"));
    connect(minimize_, &QPushButton::clicked, this, &QWidget::showMinimized);
    connect(close_, &QPushButton::clicked, this, &QWidget::close);
    // O conteudo comeca depois do cabecalho e fica a Gutter da borda dourada nas laterais e quase isso na base.
    setContentsMargins(Edge + Gutter, ContentTop, Edge + Gutter, Edge + Gutter - 4);
}

void FramelessWindow::resizeEvent(QResizeEvent *) {
    const int y = HeaderTop, gap = 4;
    close_->move(width() - Edge - Gutter - CaptionButtonWidth, y);
    minimize_->move(close_->x() - gap - CaptionButtonWidth, y);
}

void FramelessWindow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.drawTiledPixmap(rect(), Theme::stone());
    Theme::goldFrame(p, rect(), 2);
    const int left = Edge + Gutter, top = HeaderTop, width = minimize_->x() - left - 12;
    if (width <= 0) return;
    const QFont titleFont = Theme::font(12, true), captionFont = Theme::font(8);
    const QFontMetrics tm(titleFont), cm(captionFont);
    p.setFont(titleFont);
    p.setPen(Theme::Gold);
    p.drawText(QRect(left, top, width, tm.height() + 2), Qt::AlignLeft | Qt::AlignTop, tm.elidedText(bandTitle_, Qt::ElideRight, width));
    p.setFont(captionFont);
    p.setPen(Theme::Muted);
    p.drawText(QRect(left, top + tm.height() + 2, width, cm.height() + 2), Qt::AlignLeft | Qt::AlignTop, cm.elidedText(bandCaption_, Qt::ElideRight, width));
}

// Bordas laterais e de baixo redimensionam; o cabecalho arrasta a janela.
Qt::Edges FramelessWindow::edgesAt(QPoint p) const {
    Qt::Edges edges;
    if (p.x() < Edge) edges |= Qt::LeftEdge;
    if (p.x() >= width() - Edge) edges |= Qt::RightEdge;
    if (p.y() >= height() - Edge) edges |= Qt::BottomEdge;
    return edges;
}

void FramelessWindow::mouseMoveEvent(QMouseEvent *e) {
    const Qt::Edges edges = edgesAt(e->position().toPoint());
    if (edges == (Qt::LeftEdge | Qt::BottomEdge) || edges == (Qt::RightEdge | Qt::BottomEdge)) setCursor(edges & Qt::LeftEdge ? Qt::SizeBDiagCursor : Qt::SizeFDiagCursor);
    else if (edges & (Qt::LeftEdge | Qt::RightEdge)) setCursor(Qt::SizeHorCursor);
    else if (edges & Qt::BottomEdge) setCursor(Qt::SizeVerCursor);
    else unsetCursor();
}

void FramelessWindow::mousePressEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton || !windowHandle()) return;
    const QPoint pos = e->position().toPoint();
    if (const Qt::Edges edges = edgesAt(pos)) windowHandle()->startSystemResize(edges);
    else if (pos.y() < ContentTop) windowHandle()->startSystemMove();
}
