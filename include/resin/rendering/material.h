#ifndef MATERIAL_H
#define MATERIAL_H

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "texture.h"
#include "shaderclass.h"

enum class TextureType
{
    BaseColor,
    Normal,
    Metallic,
    Roughness,
    //AmbientOcclusion,
    //Height,
    //Emissive,
    //Opacity

    Count
};

constexpr size_t TextureTypeCount = static_cast<size_t>(TextureType::Count);

enum class EffectType { Mask };

struct LayerEffect
{
    EffectType type = EffectType::Mask;
    std::string name = "Mask";
    std::string path;                  // greyscale image
    bool visible = true;
};

struct SubLayer
{
    std::string name = "Fill Color";
    std::string path;                  // image, if any
    glm::vec3 color = glm::vec3(1.0f);
    bool hasColor = false;             // false = not set
    bool visible = true;
    float opacity = 1.0f;

    std::vector<LayerEffect> effects;

    bool NeedsComposite() const
    {
        if (opacity < 1.0f) return true;
        for (const auto& effect : effects)
            if (effect.visible && !effect.path.empty()) return true;
        return false;
    }
};

// One input (base color, normal, ...) inside a material layer
struct ChannelLayer
{
    // Starts with one "Fill Color"
    std::vector<SubLayer> subLayers = std::vector<SubLayer>(1);
    bool visible = true;
    bool expanded = true;              // tree state

    // Topmost visible sublayer that has an image or a color
    const SubLayer* Top() const
    {
        if (!visible) return nullptr;
        for (const auto& sub : subLayers)
            if (sub.visible && (sub.hasColor || !sub.path.empty()))
                return &sub;
        return nullptr;
    }

    std::string ImagePath() const      // empty if a color is on top
    {
        const SubLayer* top = Top();
        return top ? top->path : std::string();
    }
};

struct MaterialLayer
{
    std::string name = "Material Layer";
    bool visible = true;
    bool expanded = true;
    // Indexed by TextureType; empty = this layer doesn't have that channel
    std::array<std::optional<ChannelLayer>, TextureTypeCount> channels{};

    MaterialLayer() { channels[static_cast<size_t>(TextureType::BaseColor)].emplace(); }

    const SubLayer* Top(size_t channel) const
    {
        return channels[channel] ? channels[channel]->Top() : nullptr;
    }
};

struct MaterialTexture
{
    TextureType type;
    std::shared_ptr<Texture> texture;
};

// What the material looked like before any layer edited it
struct ImportedValues
{
    glm::vec4 baseColor;
    float metallic;
    float roughness;
    std::array<std::shared_ptr<Texture>, TextureTypeCount> textures;
};

class Material
{
public:

    std::string name = "New Material";

    // PBR properties
    glm::vec4 baseColor = glm::vec4(1.0f);
    float metallic = 0.0f;
    float roughness = 0.5f;
    float ao = 1.0f;
    float opacity = 1.0f;

    // Texture channels
    std::array<std::shared_ptr<Texture>, TextureTypeCount> textures{};

    // Top of the stack is index 0. Never empty.
    std::vector<MaterialLayer> layers = std::vector<MaterialLayer>(1);

    // Filled in just before the first layer edit
    std::optional<ImportedValues> imported;

    // Image path currently loaded per channel, to avoid reloading it
    std::array<std::string, TextureTypeCount> appliedPaths{};

    // What the model shows: the highest visible material layer (no blending yet)
    const SubLayer* Top(size_t channel) const
    {
        for (const auto& layer : layers)
            if (layer.visible)
                return layer.Top(channel);
        return nullptr;
    }

    ///
    /// SetTexture allows us to access channels easier and prevent adding
    /// two of the same map to the same channel. (material->GetTexture(TextureType::Normal);)
    ///
    /// \Todo: add texture caching
    ///

    void SetTexture(TextureType type, std::shared_ptr<Texture> texture)
    {
        textures[static_cast<size_t>(type)] = std::move(texture);
    }

    std::shared_ptr<Texture> GetTexture(TextureType type) const
    {
        return textures[static_cast<size_t>(type)];
    }
};

#endif // MATERIAL_H