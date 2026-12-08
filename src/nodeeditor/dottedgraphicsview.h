#pragma once

#include <QtNodes/GraphicsView>
#include <QtNodes/BasicGraphicsScene>
#include <QPixmap>

class DottedGraphicsView : public QtNodes::GraphicsView
{
public:
    explicit DottedGraphicsView(QtNodes::BasicGraphicsScene *scene);

protected:
    void drawBackground(QPainter *painter, const QRectF &r) override;

private:
    void rebuildTile(int sizePx, qreal scale, qreal dpr);

    QPixmap m_tile;
    int     m_tileSize = 0;
    qreal   m_tileDpr  = 0.0;
};