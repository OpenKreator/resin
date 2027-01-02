#pragma once

#include <QColor>
#include <QIcon>
#include <QPainter>
#include <QPixmap>

enum class LayerIcon { AddLayer, AddChannel, AddSubLayer, Color, Image, Delete, Mask };

inline QIcon MakeLayerIcon(LayerIcon kind)
{
    // Same order as LayerIcon
    static const char* const Files[] = {
        "add-layer", "add-channel", "add-sublayer", "color", "image", "delete"
    };
    const QString path = QString(":/icons/%1.png").arg(Files[static_cast<int>(kind)]);

    QPixmap pixmap(64, 64);              // sharp up to 32px at 200% scaling
    pixmap.fill(Qt::transparent);

    QPainter p(&pixmap);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    QIcon(path).paint(&p, pixmap.rect());

    // Flaticon icons are usually black: keep the shape, replace the color
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(pixmap.rect(), QColor("#cccccc"));
    p.end();

    return QIcon(pixmap);
}