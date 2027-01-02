#pragma once

#include <QIcon>
#include <QMouseEvent>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QTreeWidget>
#include <functional>

// Substance Painter style layer stack
namespace LayerStyle
{
constexpr int VisibleRole = Qt::UserRole + 1;
constexpr int EyeWidth = 30, ArrowWidth = 24, Indent = 18, Gap = 8;

constexpr int OpacityRole = Qt::UserRole + 2;
constexpr int OpacityWidth = 56;

inline const char* const Panel = R"(
#LayersBar { background: #333333; border-bottom: 1px solid #1d1d1d;}

#LayersBar QToolButton {
    background: #333333;   /* test color */
    border: 1px solid #1d1d1d;
    border-radius: 2px;
    padding: 1px;
}
#LayersBar QToolButton:hover { background: #4a4a4a; border-color: #5a5a5a; }
#LayersBar QToolButton:pressed { background: #2f2f2f; }
#LayersBar QToolButton:disabled { background: transparent; }
#LayersBar QToolButton::menu-indicator { image: none; }

QTreeWidget { background: #2b2b2b; border-top: 1px solid #1d1d1d; }
QToolButton { background: transparent; border: none; border-radius: 2px; padding: 3px; }
QToolButton:hover { background: #4a4a4a; }
QToolButton:pressed { background: #1d1d1d; }
QToolButton::menu-indicator { image: none; }

QTreeWidget {
    background: #2b2b2b;
    border: none;
    padding: 0px;
    margin: 0px;
}

QTreeWidget::viewport {
    background: #2b2b2b;
    border: none;
    padding: 0px;
    margin: 0px;
}

QTreeWidget::item {
    padding: 0px;
    margin: 0px;
    border: none;
}
)";
}

class LayerDelegate : public QStyledItemDelegate
{
public:
    explicit LayerDelegate(QTreeWidget* tree) : QStyledItemDelegate(tree), m_Tree(tree) {}
    std::function<void(const QModelIndex&)> onEyeClicked;
    std::function<void(const QModelIndex&, const QPoint&)> onOpacityClicked;

    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex& index) const override
    {
        const int depth = Depth(index);
        return QSize(160, depth == 0 ? 46 : depth == 1 ? 32 : depth == 2 ? 30 : 28);
    }

    void paint(QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        using namespace LayerStyle;
        const bool parentsOn = ParentsVisible(index);
        const bool visible = parentsOn && index.data(VisibleRole).toBool();
        const bool selected = option.state & QStyle::State_Selected;
        const bool hover = option.state & QStyle::State_MouseOver;
        const int depth = Depth(index);
        const QRect r = option.rect;
        const QColor ink("#cccccc");

        p->save();

        // Row, eye column and separators
        QColor row(depth == 0 ? "#383838" : "#2f2f2f");
        if (selected) row = QColor("#4b5663");
        else if (hover) row = QColor("#424242");
        p->fillRect(r, row);
        p->fillRect(QRect(r.left(), r.top(), EyeWidth, r.height()), QColor("#2b2b2b"));
        p->fillRect(QRect(r.left(), r.bottom(), r.width(), 1), QColor("#1d1d1d"));
        p->fillRect(QRect(r.left() + EyeWidth - 1, r.top(), 1, r.height()), QColor("#1d1d1d"));

        // Connector lines between a channel and its sublayers
        const QColor line("#777777");
        const QRect box = ThumbRect(r, depth);
        const int midY = box.center().y();

        if (depth < 2 && index.model()->hasChildren(index))
        //if ((depth == 1 || depth == 2) && index.model()->hasChildren(index) && m_Tree->isExpanded(index))
{
    const int x = box.left() + box.width() / 2;
    p->fillRect(QRect(QPoint(x, box.bottom() + 2), QPoint(x, r.bottom())), line);
}
if (depth >= 2)
{
    const int x = box.left() - Indent + 11;        // under the parent's center
    const bool last = index.row() == index.model()->rowCount(index.parent()) - 1;
    p->fillRect(QRect(QPoint(x, r.top()), QPoint(x, last ? midY : r.bottom())), line);
    p->fillRect(QRect(QPoint(x, midY), QPoint(box.left() - 2, midY)), line);
}
if (depth == 3)
{
    // Keep the channel's line running past the effects to the next sublayer
    const QModelIndex sub = index.parent();
    if (sub.row() < sub.model()->rowCount(sub.parent()) - 1)
        p->fillRect(QRect(box.left() - 2 * Indent + 11, r.top(), 1, r.height()), line);
}

        // Eye
        p->setRenderHint(QPainter::Antialiasing);
        p->setOpacity(visible ? 1.0 : 0.4);
        p->setPen(QPen(ink, 1.3));
        const QPointF eye(r.left() + EyeWidth / 2.0, r.center().y());
        p->drawEllipse(eye, 7, 4.5);
        p->setBrush(ink);
        p->drawEllipse(eye, 2, 2);
        p->setBrush(Qt::NoBrush);
        if (!visible)
            p->drawLine(eye + QPointF(-7, 6), eye + QPointF(7, -6));

        // Thumbnail
        const QRect thumb = ThumbRect(r, depth);
        index.data(Qt::DecorationRole).value<QIcon>().paint(p, thumb);
        p->setRenderHint(QPainter::Antialiasing, false);
        p->setPen(QColor(selected ? "#6fb1ee" : "#161616"));
        p->drawRect(thumb.adjusted(-1, -1, 0, 0));

        // Name
        const QRect name = NameRect(r, depth);
        p->setPen(selected ? QColor(Qt::white) : ink);
        p->setFont(option.font);
        p->drawText(name, Qt::AlignVCenter | Qt::AlignLeft,
                    option.fontMetrics.elidedText(index.data().toString(), Qt::ElideRight, name.width()));

        // Expand arrow
        if (index.model()->hasChildren(index))
        {
            p->setRenderHint(QPainter::Antialiasing);
            p->setPen(QPen(ink, 1.3));
            const QPointF a(r.right() - ArrowWidth / 2.0, r.center().y());
            const QPointF down[] = { a + QPointF(-4, -2), a + QPointF(0, 2), a + QPointF(4, -2) };
            const QPointF side[] = { a + QPointF(2, -4), a + QPointF(-2, 0), a + QPointF(2, 4) };
            p->drawPolyline(m_Tree->isExpanded(index) ? down : side, 3);
        }

        if (depth == 2)
{
    p->setOpacity(visible ? 1.0 : 0.4);
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(ink, 1.2));
    const QRect number(r.right() - OpacityWidth, r.top(), OpacityWidth - 18, r.height());
    p->drawText(number, Qt::AlignVCenter | Qt::AlignRight,
            QString::number(index.data(OpacityRole).toInt()) + "%");
    const QPointF a(r.right() - 10, r.center().y());
    const QPointF chevron[] = { a + QPointF(-3, -1.5), a + QPointF(0, 1.5), a + QPointF(3, -1.5) };
    p->drawPolyline(chevron, 3);
}

        p->restore();
    }

    bool editorEvent(QEvent* event, QAbstractItemModel* model,
                     const QStyleOptionViewItem& option, const QModelIndex& index) override
    {
        using namespace LayerStyle;
        const auto kind = event->type();
        if (kind == QEvent::MouseButtonPress || kind == QEvent::MouseButtonDblClick)
        {
            auto* mouse = static_cast<QMouseEvent*>(event);

            if (kind == QEvent::MouseButtonPress && mouse->button() == Qt::LeftButton && Depth(index) == 2
    && mouse->position().x() > option.rect.right() - OpacityWidth)
{
    onOpacityClicked(index, m_Tree->viewport()->mapToGlobal(
        QPoint(option.rect.right() - 160, option.rect.bottom())));
    return true;
}

            const int x = mouse->position().toPoint().x();
            const bool onEye = x < option.rect.left() + EyeWidth;
            const bool onArrow = x > option.rect.right() - ArrowWidth && model->hasChildren(index);
            if (mouse->button() == Qt::LeftButton && (onEye || onArrow))
            {
                if (!onEye)
                    m_Tree->setExpanded(index, !m_Tree->isExpanded(index));
                else if (ParentsVisible(index))
                    onEyeClicked(index);    // locked while a parent is off
            }
        }
        return QStyledItemDelegate::editorEvent(event, model, option, index);
    }

    void updateEditorGeometry(QWidget* editor, const QStyleOptionViewItem& option,
                              const QModelIndex& index) const override
    {
        editor->setGeometry(NameRect(option.rect, Depth(index)).adjusted(-3, 4, 0, -4));
    }

private:
    static int Depth(const QModelIndex& index)
    {
        int depth = 0;
        for (auto p = index.parent(); p.isValid(); p = p.parent())
            ++depth;
        return depth;
    }

    static bool ParentsVisible(const QModelIndex& index)
    {
        for (auto p = index.parent(); p.isValid(); p = p.parent())
            if (!p.data(LayerStyle::VisibleRole).toBool())
                return false;
        return true;
    }

    static QRect ThumbRect(const QRect& row, int depth)
    {
        using namespace LayerStyle;
        const int size = depth == 0 ? 32 : depth == 3 ? 18 : 22;
        return QRect(row.left() + EyeWidth + Gap + depth * Indent,
                     row.top() + (row.height() - size) / 2, size, size);
    }

    static QRect NameRect(const QRect& row, int depth)
    {
        QRect name = row;
        name.setLeft(ThumbRect(row, depth).right() + 1 + LayerStyle::Gap);
        name.setRight(row.right() - (depth == 2 ? LayerStyle::OpacityWidth : LayerStyle::ArrowWidth));
        return name;
    }

    QTreeWidget* m_Tree;
};
