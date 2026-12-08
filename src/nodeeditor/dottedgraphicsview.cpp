#include "DottedGraphicsView.h"

#include <QPainter>
#include <QBrush>
#include <QTransform>

namespace {
constexpr double kSpacing = 20.0;               // scene units between dots
const QColor kBackground(26, 26, 26);
const QColor kDot(65, 65, 65);
}

DottedGraphicsView::DottedGraphicsView(QtNodes::BasicGraphicsScene *scene)
    : QtNodes::GraphicsView(scene)
{
    // Leave cache mode / viewport update mode at QtNodes' defaults.
}

void DottedGraphicsView::rebuildTile(int sizePx, qreal scale, qreal dpr)
{
    m_tile = QPixmap(sizePx, sizePx);   // device pixels, dpr left at 1 on purpose
    m_tile.fill(kBackground);

    QPainter p(&m_tile);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(kDot);

    const qreal radius = qMax(0.75, scale * dpr);   // dot grows a bit with zoom
    p.drawEllipse(QPointF(sizePx / 2.0, sizePx / 2.0), radius, radius);

    m_tileSize = sizePx;
    m_tileDpr  = dpr;
}

void DottedGraphicsView::drawBackground(QPainter *painter, const QRectF &r)
{
    // Not calling the base class on purpose: it draws the default grid.
    const qreal scale = transform().m11();
    const qreal dpr   = painter->device()->devicePixelRatioF();

    // Too zoomed out: dots are just noise, so draw a flat color.
    if (kSpacing * scale < 6.0) {
        painter->fillRect(r, kBackground);
        return;
    }

    const int sizePx = qMax(1, qRound(kSpacing * scale * dpr));
    if (sizePx != m_tileSize || dpr != m_tileDpr)
        rebuildTile(sizePx, scale, dpr);

    // Map 1 tile pixel to ~1 device pixel, cancelling the view's zoom.
    const qreal k = kSpacing / sizePx;
    QBrush brush(m_tile);
    brush.setTransform(QTransform::fromScale(k, k));

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, false);  // keeps the fast fill path
    painter->fillRect(r, brush);
    painter->restore();
}