#include "uvviewwidget.h"
#include "resin/rendering/model/model.h"

#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <array>
#include <set>

UVViewWidget::UVViewWidget(QWidget* parent) : QWidget(parent)
{
    setMinimumSize(250, 250);
    m_Idle.setSingleShot(true);
    m_Idle.setInterval(150);
    connect(&m_Idle, &QTimer::timeout, this, [this] { m_Dirty = true; update(); });
}

void UVViewWidget::SetModels(const std::vector<std::unique_ptr<Model>>& models)
{
    m_Layouts.clear();
    int meshIndex = 0;

    for (const auto& model : models)
    {
        for (const auto& mesh : model->Meshes())
        {
            const auto& v = mesh->Vertices();
            const auto& idx = mesh->Indices();

            Layout layout;
            layout.color = QColor::fromHsv((200 + meshIndex++ * 67) % 360, 160, 255);
            layout.edges.reserve(static_cast<int>(idx.size()));

            auto uv = [&](size_t i) { return QPointF(v[idx[i]].texUV.x, v[idx[i]].texUV.y); };

            std::set<std::array<float, 4>> seen;
            auto addEdge = [&](QPointF a, QPointF b) {
                if (b.x() < a.x() || (b.x() == a.x() && b.y() < a.y()))
                    std::swap(a, b);
                if (seen.insert({ float(a.x()), float(a.y()), float(b.x()), float(b.y()) }).second)
                    layout.edges << QLineF(a, b);
            };

            for (size_t i = 0; i + 2 < idx.size(); i += 3)
            {
                const QPointF a = uv(i), b = uv(i + 1), c = uv(i + 2);
                if (a == b && b == c)   // mesh without UVs: all zeros
                    continue;
                addEdge(a, b);
                addEdge(b, c);
                addEdge(c, a);
            }

            if (!layout.edges.isEmpty())
                m_Layouts.push_back(std::move(layout));
        }
    }
    m_Dirty = true;
    update();
}

double UVViewWidget::Scale() const
{
    return std::max(1.0, std::min(width(), height()) * 0.9 * m_Zoom);
}

QPointF UVViewWidget::Origin() const
{
    const double s = Scale();
    return QPointF((width() - s) / 2.0, (height() - s) / 2.0) + m_Pan;
}

void UVViewWidget::paintEvent(QPaintEvent*)
{
    const qreal dpr = devicePixelRatioF();
    const bool resized = m_Cache.size() != size() * dpr;
    if (m_Cache.isNull() || ((m_Dirty || resized) && !m_Idle.isActive()))
        RenderCache();

    // Move and scale the cached image to match the current view
    const double ratio = Scale() / m_CacheScale;
    const QSizeF cached = m_Cache.size() / m_Cache.devicePixelRatio();

    QPainter p(this);
    p.fillRect(rect(), QColor("#1a1a1a"));
    p.drawPixmap(QRectF(Origin() - m_CacheOrigin * ratio, cached * ratio),
                 m_Cache, QRectF(m_Cache.rect()));
}

void UVViewWidget::RenderCache()
{
    m_Cache = QPixmap(size() * devicePixelRatioF());
    m_Cache.setDevicePixelRatio(devicePixelRatioF());
    m_CacheOrigin = Origin();
    m_CacheScale = Scale();
    m_Dirty = false;

    QPainter p(&m_Cache);
    p.fillRect(rect(), QColor("#1a1a1a"));

    // Assimp's FlipUVs puts v = 0 at the top, which matches Qt's y axis,
    // so no extra flip is needed here.
    p.save();
    p.translate(Origin());
    p.scale(Scale(), Scale());

    // 0-1 tile with a 10x10 grid
    p.fillRect(QRectF(0, 0, 1, 1), QColor("#262626"));
    p.setPen(QPen(QColor("#383838"), 0));   // width 0 = always 1 px
    for (int i = 0; i <= 10; ++i)
    {
        const double t = i / 10.0;
        p.drawLine(QLineF(t, 0, t, 1));
        p.drawLine(QLineF(0, t, 1, t));
    }

    p.setRenderHint(QPainter::Antialiasing);
    for (const auto& layout : m_Layouts)
    {
        p.setPen(QPen(layout.color, 0));
        p.drawLines(layout.edges);
    }
    p.restore();

    if (m_Layouts.empty())
    {
        p.setPen(QColor("#888888"));
        p.drawText(rect(), Qt::AlignCenter, "No UVs to display");
    }
}

void UVViewWidget::mousePressEvent(QMouseEvent* event)
{
    m_LastMouse = event->position();
}

void UVViewWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (event->buttons() & (Qt::LeftButton | Qt::MiddleButton))
    {
        m_Pan += event->position() - m_LastMouse;
        m_LastMouse = event->position();
        Interact();
    }
}

void UVViewWidget::wheelEvent(QWheelEvent* event)
{
    // Zoom around the cursor
    const QPointF mouse = event->position();
    const QPointF uv = (mouse - Origin()) / Scale();

    m_Zoom = std::clamp(m_Zoom * std::pow(1.15, event->angleDelta().y() / 120.0), 0.1, 50.0);
    m_Pan += mouse - (Origin() + uv * Scale());
    Interact();
}

void UVViewWidget::mouseDoubleClickEvent(QMouseEvent*)
{
    m_Zoom = 1.0;
    m_Pan = QPointF();
    m_Dirty = true;
    update();
}

void UVViewWidget::Interact()
{
    m_Idle.start();
    update();
}