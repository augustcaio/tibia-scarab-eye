#include "LayerList.h"
#include <QMouseEvent>
#include <QPainter>
#include <QStyledItemDelegate>

namespace {
class Delegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override { return QSize(100, LayerList::RowHeight); }
    void paint(QPainter *p, const QStyleOptionViewItem &opt, const QModelIndex &index) const override {
        const bool selected = opt.state & QStyle::State_Selected, hidden = index.data(Qt::UserRole + 1).toBool(), locked = index.data(Qt::UserRole + 2).toBool();
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->fillRect(opt.rect, selected ? QColor(92, 82, 58) : QColor(39, 39, 37));
        const QColor ink = hidden ? QColor(120, 120, 112) : QColor(0xe6, 0xe2, 0xd2), gold(0xd4, 0xa8, 0x40);
        // olho
        const QRect eye(opt.rect.x() + LayerList::EyeX, opt.rect.y() + 7, 16, 12);
        p->setPen(QPen(ink, 1.5)); p->setBrush(Qt::NoBrush);
        p->drawEllipse(eye);
        if (!hidden) { p->setBrush(ink); p->drawEllipse(eye.center(), 3, 3); }
        else p->drawLine(eye.left() - 1, eye.bottom() + 1, eye.right() + 1, eye.top() - 1);
        // cadeado
        const QColor lockColor = locked ? gold : QColor(110, 110, 102);
        const QRect lock(opt.rect.x() + LayerList::LockX + 2, opt.rect.y() + 5, 11, 16), body(lock.x(), lock.y() + 7, lock.width(), lock.height() - 7);
        p->setPen(QPen(lockColor, 1.5));
        if (locked) { p->setBrush(lockColor); p->drawRect(body); } else { p->setBrush(Qt::NoBrush); p->drawRect(body); }
        p->setBrush(Qt::NoBrush);
        p->drawArc(lock.x() + 2, lock.y(), lock.width() - 4, 12, 180 * 16, (locked ? 180 : 140) * 16);
        // nome
        p->setPen(ink);
        p->drawText(QRect(opt.rect.x() + LayerList::TextX, opt.rect.y(), opt.rect.width() - LayerList::TextX - 4, opt.rect.height()), Qt::AlignLeft | Qt::AlignVCenter, p->fontMetrics().elidedText(index.data().toString(), Qt::ElideRight, opt.rect.width() - LayerList::TextX - 4));
        p->setPen(QColor(58, 58, 55));
        p->drawLine(opt.rect.left(), opt.rect.bottom(), opt.rect.right(), opt.rect.bottom());
        p->restore();
    }
};
}

LayerList::LayerList(QWidget *parent) : QListWidget(parent) {
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setItemDelegate(new Delegate(this));
    setFrameShape(QFrame::StyledPanel);
    connect(this, &QListWidget::itemSelectionChanged, this, [this] { if (!binding_) emit selectionEdited(selectedIds()); });
}

void LayerList::setAreas(const QList<RegionSpec> &areas, const QStringList &selected) {
    binding_ = true;
    clear();
    for (int i = areas.size() - 1; i >= 0; i--) {
        auto *item = new QListWidgetItem(areas[i].name);
        item->setData(Qt::UserRole, areas[i].obsId);
        item->setData(Qt::UserRole + 1, areas[i].hidden);
        item->setData(Qt::UserRole + 2, areas[i].locked);
        addItem(item);
        if (selected.contains(areas[i].obsId)) item->setSelected(true);
    }
    binding_ = false;
}

QStringList LayerList::selectedIds() const {
    QStringList ids;
    for (QListWidgetItem *item : selectedItems()) ids << item->data(Qt::UserRole).toString();
    return ids;
}

void LayerList::mousePressEvent(QMouseEvent *e) {
    QListWidgetItem *item = itemAt(e->position().toPoint());
    if (item && e->button() == Qt::LeftButton) {
        const int x = e->position().toPoint().x();
        const QString id = item->data(Qt::UserRole).toString();
        if (x >= EyeX && x < EyeX + IconWidth) { emit eyeClicked(id); return; }
        if (x >= LockX && x < LockX + IconWidth) { emit lockClicked(id); return; }
    }
    QListWidget::mousePressEvent(e);
}
