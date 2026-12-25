#pragma once

#include <QWidget>
#include <QColor>
#include <QPixmap>
#include <QTimer>
#include <QLineF>
#include <QPointF>
#include <QVector>
#include <memory>
#include <vector>

class Model;

// 2D view of the UV layout. Drag to pan, scroll to zoom, double-click to reset.
// No Q_OBJECT needed: it declares no signals or slots.
class UVViewWidget : public QWidget
{
public:
    explicit UVViewWidget(QWidget* parent = nullptr);

    // Copies the UV edges, so no pointers into the models are kept.
    void SetModels(const std::vector<std::unique_ptr<Model>>& models);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;

private:
    struct Layout { QVector<QLineF> edges; QColor color; };

    double Scale() const;    // pixels per UV unit
    QPointF Origin() const;  // screen position of UV (0,0)

    void RenderCache();
    void Interact();          // show the cached image now, redraw sharp when idle

    std::vector<Layout> m_Layouts;
    QPixmap m_Cache;
    QPointF m_CacheOrigin;
    double m_CacheScale = 1.0;
    bool m_Dirty = true;
    QTimer m_Idle;
    double m_Zoom = 1.0;
    QPointF m_Pan;
    QPointF m_LastMouse;
};