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
    QPixmap createDotPattern();
    QPixmap m_pattern;
};