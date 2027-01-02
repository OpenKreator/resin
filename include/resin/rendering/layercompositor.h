#pragma once

#include <QImage>
#include <QPainter>
#include <algorithm>
#include <utility>
#include <vector>

#include "resin/rendering/material.h"

// The imported value that sits under a channel's sublayers
inline QColor UnderColor(TextureType type, const glm::vec4& base, float metallic,
                         float roughness, bool hasMap)
{
    if (type == TextureType::BaseColor) return QColor::fromRgbF(base.r, base.g, base.b);
    if (type == TextureType::Metallic) return QColor::fromRgbF(metallic, metallic, metallic);
    if (type == TextureType::Roughness) return QColor::fromRgbF(roughness, roughness, roughness);
    return hasMap ? QColor(Qt::white) : QColor(128, 128, 255);   // flat normal
}

// Black hides, white keeps: multiplies the layer's alpha by the mask's grey value
inline void ApplyMask(QImage& layer, const QImage& mask)
{
    QImage alpha = mask.scaled(layer.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                       .convertToFormat(QImage::Format_Grayscale8);
    alpha.reinterpretAsFormat(QImage::Format_Alpha8);

    QPainter p(&layer);
    p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
    p.drawImage(0, 0, alpha);
}

// Blends the visible sublayers, bottom to top, over the imported map or value.
// "factor" tints the map, or fills the canvas if there is no map.
inline QImage CompositeChannel(const ChannelLayer& channel, const QImage& under,
                               const QColor& factor)
{
    constexpr int MaxSize = 2048;
    QSize size(4, 4);                    // enough if everything is a flat color
    if (!under.isNull()) size = size.expandedTo(under.size());

    struct Entry
    {
        const SubLayer* sub;
        QImage image;
        std::vector<QImage> masks;
    };

    // Load first, so the canvas can match the largest image
    std::vector<Entry> stack;
    for (auto it = channel.subLayers.rbegin(); it != channel.subLayers.rend(); ++it)
    {
        if (!it->visible || (!it->hasColor && it->path.empty())) continue;

        Entry entry{ &*it, QImage(), {} };
        if (!it->path.empty())
        {
            entry.image = QImage(QString::fromStdString(it->path));
            if (entry.image.isNull()) continue;
            size = size.expandedTo(entry.image.size());
        }
        for (const LayerEffect& effect : it->effects)
        {
            if (!effect.visible || effect.path.empty()) continue;
            QImage mask(QString::fromStdString(effect.path));
            if (mask.isNull()) continue;
            size = size.expandedTo(mask.size());
            entry.masks.push_back(mask);
        }
        stack.push_back(std::move(entry));
    }
    size = size.boundedTo(QSize(MaxSize, MaxSize));

    QImage canvas(size, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(factor);

    QPainter p(&canvas);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    if (!under.isNull())
    {
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.drawImage(canvas.rect(), under);
        p.setCompositionMode(QPainter::CompositionMode_Multiply);
        p.fillRect(canvas.rect(), factor);
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    }

    for (const Entry& entry : stack)
    {
        // Build the sublayer on its own, so its effects touch nothing else
        QImage layer(size, QImage::Format_ARGB32_Premultiplied);
        if (entry.image.isNull())
        {
            const glm::vec3& c = entry.sub->color;
            layer.fill(QColor::fromRgbF(c.r, c.g, c.b));
        }
        else
        {
            layer = entry.image.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                        .convertToFormat(QImage::Format_ARGB32_Premultiplied);
        }
        for (const QImage& mask : entry.masks)
            ApplyMask(layer, mask);

        p.setOpacity(entry.sub->opacity);   // blend modes will go here too
        p.drawImage(0, 0, layer);
    }
    p.end();

    return canvas.convertToFormat(QImage::Format_RGBA8888);
}