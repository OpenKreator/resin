#include "DottedGraphicsView.h"

#include <QPainter>
#include <QPixmap>
#include <QBrush>

DottedGraphicsView::DottedGraphicsView(QtNodes::BasicGraphicsScene *scene)
    : QtNodes::GraphicsView(scene)
    , m_pattern(createDotPattern())
{
    setRenderHint(QPainter::Antialiasing, true);
}

QPixmap DottedGraphicsView::createDotPattern()
{
    constexpr int spacing = 20;
    constexpr int radius = 1;

    QPixmap pattern(spacing, spacing);
    pattern.fill(QColor(26, 26, 26));

    QPainter painter(&pattern);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(65, 65, 65));
    painter.drawEllipse(QPointF(spacing / 2.0, spacing / 2.0), radius, radius);

    return pattern;
}

void DottedGraphicsView::drawBackground(QPainter *painter, const QRectF &r)
{
    // Not calling the base class on purpose: it draws the default grid.
    painter->fillRect(r, QBrush(m_pattern));
}