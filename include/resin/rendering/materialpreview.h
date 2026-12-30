#pragma once

#include <QDateTime>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QImageReader>
#include <QPixmap>
#include <algorithm>
#include <cmath>

#include "resin/rendering/glwidget.h"   // Material, MaterialLayer, glm

namespace preview
{
// Small cached copy, so big textures are only decoded once
inline QImage Load(const std::string& path)
{
    if (path.empty()) return {};

    static QHash<QString, QImage> cache;
    const QString file = QString::fromStdString(path);
    const QString key = file + QFileInfo(file).lastModified().toString(Qt::ISODateWithMs);

    auto found = cache.find(key);
    if (found == cache.end())
    {
        QImageReader reader(file);
        reader.setScaledSize(QSize(128, 128));
        found = cache.insert(key, reader.read().convertToFormat(QImage::Format_RGB32));
    }
    return *found;
}

inline glm::vec3 Sample(const QImage& image, float u, float v)
{
    const int x = std::clamp(int((u - std::floor(u)) * image.width()), 0, image.width() - 1);
    const int y = std::clamp(int(v * image.height()), 0, image.height() - 1);
    const QRgb p = image.pixel(x, y);
    return glm::vec3(qRed(p), qGreen(p), qBlue(p)) / 255.0f;
}
}

// Lit sphere showing one material layer on its own
inline QPixmap RenderLayerPreview(const MaterialLayer& layer, const Material& mat, int size = 64)
{
    // Unset channels use the imported flat values
    const glm::vec3 baseValue(mat.imported ? mat.imported->baseColor : mat.baseColor);
    const float metalValue = mat.imported ? mat.imported->metallic : mat.metallic;
    const float roughValue = mat.imported ? mat.imported->roughness : mat.roughness;

    const SubLayer* tops[TextureTypeCount];
    QImage maps[TextureTypeCount];
    for (size_t i = 0; i < TextureTypeCount; ++i)
    {
        tops[i] = layer.Top(i);
        if (tops[i]) maps[i] = preview::Load(tops[i]->path);
    }

    auto value = [&](TextureType type, const glm::vec3& fallback, float u, float v) {
        const size_t i = static_cast<size_t>(type);
        if (!maps[i].isNull()) return preview::Sample(maps[i], u, v);
        if (tops[i] && tops[i]->hasColor) return tops[i]->color;
        return fallback;
    };

    const float pi = 3.14159265f;
    const glm::vec3 view(0.0f, 0.0f, 1.0f);
    const glm::vec3 light = glm::normalize(glm::vec3(-0.5f, 0.6f, 0.62f));
    const glm::vec3 halfway = glm::normalize(light + view);
    const float radius = size * 0.5f;

    QImage out(size, size, QImage::Format_ARGB32);
    out.fill(Qt::transparent);

    for (int py = 0; py < size; ++py)
        for (int px = 0; px < size; ++px)
        {
            const float x = (px + 0.5f - radius) / radius;
            const float y = (radius - py - 0.5f) / radius;
            const float r = std::sqrt(x * x + y * y);
            if (r >= 1.0f) continue;

            glm::vec3 n(x, y, std::sqrt(1.0f - r * r));
            const float u = std::atan2(n.x, n.z) / pi + 0.5f;
            const float v = std::acos(n.y) / pi;

            const size_t normalIndex = static_cast<size_t>(TextureType::Normal);
            if (!maps[normalIndex].isNull())
            {
                const glm::vec3 t = glm::normalize(glm::cross(glm::vec3(0, 1, 0), n));
                const glm::vec3 b = glm::cross(n, t);
                const glm::vec3 m = preview::Sample(maps[normalIndex], u, v) * 2.0f - 1.0f;
                n = glm::normalize(t * m.x + b * m.y + n * m.z);
            }

            const glm::vec3 albedo = glm::pow(value(TextureType::BaseColor, baseValue, u, v), glm::vec3(2.2f));
            const float metal = value(TextureType::Metallic, glm::vec3(metalValue), u, v).r;
            const float rough = value(TextureType::Roughness, glm::vec3(roughValue), u, v).r;

            const float nl = std::max(glm::dot(n, light), 0.0f);
            const float nh = std::max(glm::dot(n, halfway), 0.0f);
            const float a = std::max(rough * rough, 0.05f);
            const float d = nh * nh * (a * a - 1.0f) + 1.0f;
            const float ggx = a * a / (pi * d * d);

            const glm::vec3 f0 = glm::mix(glm::vec3(0.04f), albedo, metal);
            const glm::vec3 diffuse = albedo * (1.0f - metal);

            // Fake studio environment: brighter above, flatter when rough
            const float up = 2.0f * n.z * n.y;
            const float env = glm::mix(glm::smoothstep(-0.4f, 0.9f, up), 0.35f, rough);

            glm::vec3 color = (diffuse + f0 * ggx * 0.8f) * nl * 0.9f
                            + diffuse * 0.2f
                            + f0 * env;
            color = glm::pow(glm::clamp(color, 0.0f, 1.0f), glm::vec3(1.0f / 2.2f));

            const int alpha = int(std::min((1.0f - r) * radius, 1.0f) * 255.0f);
            out.setPixel(px, py, qRgba(int(color.r * 255), int(color.g * 255), int(color.b * 255), alpha));
        }

    return QPixmap::fromImage(out);
}
