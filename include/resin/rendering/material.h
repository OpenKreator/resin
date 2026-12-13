#ifndef MATERIAL_H
#define MATERIAL_H

#include <memory>
#include <vector>

#include <glm/glm.hpp>

#include "texture.h"
#include "shaderclass.h"

enum class TextureType
{
    BaseColor,
    //Normal,
    Metallic,
    Roughness,
    //AmbientOcclusion,
    //Height,
    //Emissive,
    //Opacity

    Count
};

struct MaterialTexture
{
    TextureType type;
    std::shared_ptr<Texture> texture;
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
    std::array<
        std::shared_ptr<Texture>,
        static_cast<size_t>(TextureType::Count)
        > textures{};

    ///
    /// SetTexture allows us to access channels easier and prevent adding
    /// two of the same map to the same channel. (material->GetTexture(TextureType::Normal);)
    ///
    /// \Todo: add texture caching
    ///

    void SetTexture(
        TextureType type,
        std::shared_ptr<Texture> texture
        )
    {
        textures[static_cast<size_t>(type)] = std::move(texture);
    }

    std::shared_ptr<Texture> GetTexture(TextureType type) const
    {
        return textures[static_cast<size_t>(type)];
    }
};

#endif // MATERIAL_H
