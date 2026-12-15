
#include "../include/resin/rendering/model/model.h"

#include <filesystem>
#include <utility>

void Model::Draw(Shader& shader, Camera& camera)
{
    for (auto& mesh : meshes)
    {
        mesh->Draw(shader, camera);
    }
}

void Model::loadModel(const std::string& path)
{
    Assimp::Importer import;

    const aiScene* scene = import.ReadFile(
        path,
        aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenNormals | aiProcess_CalcTangentSpace
        );

    if (!scene ||
        (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) ||
        !scene->mRootNode)
    {
        std::cout << "ERROR::ASSIMP::"
                  << import.GetErrorString() << std::endl;
        return;
    }

    std::cout << "SUCCESS::ASSIMP" << std::endl;

    directory = std::filesystem::path(path).parent_path().string();

    // Create one cache slot for every Assimp material.
    materials.resize(scene->mNumMaterials);

    processNode(scene->mRootNode, scene);
}

void Model::processNode(aiNode* node, const aiScene* scene)
{
    for (unsigned int i = 0; i < node->mNumMeshes; i++)
    {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.push_back(processMesh(mesh, scene));
    }

    for (unsigned int i = 0; i < node->mNumChildren; i++)
    {
        processNode(node->mChildren[i], scene);
    }
}

std::unique_ptr<Mesh> Model::processMesh(
    aiMesh* mesh,
    const aiScene* scene)
{
    std::vector<Vertex> vertices;
    std::vector<GLuint> indices;

    // Process vertex data.
    for (unsigned int i = 0; i < mesh->mNumVertices; i++)
    {
        Vertex vertex;

        vertex.position = glm::vec3(
            mesh->mVertices[i].x,
            mesh->mVertices[i].y,
            mesh->mVertices[i].z
            );

        if (mesh->HasNormals())
        {
            vertex.normal = glm::vec3(
                mesh->mNormals[i].x,
                mesh->mNormals[i].y,
                mesh->mNormals[i].z
                );
        }
        else
        {
            vertex.normal = glm::vec3(0.0f, 1.0f, 0.0f);
        }

        if (mesh->mTextureCoords[0])
        {
            vertex.texUV = glm::vec2(
                mesh->mTextureCoords[0][i].x,
                mesh->mTextureCoords[0][i].y
                );
        }
        else
        {
            vertex.texUV = glm::vec2(0.0f);
        }
        if (mesh->HasTangentsAndBitangents())
        {
            vertex.tangent = glm::vec3(
                mesh->mTangents[i].x,
                mesh->mTangents[i].y,
                mesh->mTangents[i].z
                );

            vertex.bitangent = glm::vec3(
                mesh->mBitangents[i].x,
                mesh->mBitangents[i].y,
                mesh->mBitangents[i].z
                );
        }
        else
        {
            vertex.tangent = glm::vec3(0.0f);
            vertex.bitangent = glm::vec3(0.0f);
        }

        vertices.push_back(vertex);
    }

    // Process indices.
    for (unsigned int i = 0; i < mesh->mNumFaces; i++)
    {
        const aiFace& face = mesh->mFaces[i];

        for (unsigned int j = 0; j < face.mNumIndices; j++)
        {
            indices.push_back(face.mIndices[j]);
        }
    }

    // Select the material for this mesh.
    std::shared_ptr<Material> meshMaterial;

    if (overrideMaterial)
    {
        // Use Resin's custom material.
        meshMaterial = overrideMaterial;
    }
    else if (mesh->mMaterialIndex < scene->mNumMaterials)
    {
        // Otherwise, use the imported Assimp material.
        meshMaterial = processMaterial(
            scene->mMaterials[mesh->mMaterialIndex],
            mesh->mMaterialIndex
            );
    }
    else
    {
        // Fallback material.
        meshMaterial = std::make_shared<Material>();
        meshMaterial->name = "Default Material";
    }

    return std::make_unique<Mesh>(
        gl,
        vertices,
        indices,
        meshMaterial
        );
}

std::shared_ptr<Material> Model::processMaterial(
    aiMaterial* aiMat,
    unsigned int materialIndex)
{
    // Return the existing material if another mesh already uses it.
    if (materials[materialIndex])
    {
        return materials[materialIndex];
    }

    auto material = std::make_shared<Material>();

    // Give the material a name if Assimp provides one.
    aiString materialName;

    if (aiMat->Get(AI_MATKEY_NAME, materialName) == AI_SUCCESS)
    {
        material->name = materialName.C_Str();
    }

    // Load diffuse/base color.
    aiColor4D color;

    if (aiGetMaterialColor(
            aiMat,
            AI_MATKEY_COLOR_DIFFUSE,
            &color) == AI_SUCCESS)
    {
        material->baseColor = glm::vec4(
            color.r,
            color.g,
            color.b,
            color.a
            );
    }

    // Load the first diffuse texture as the base color texture.
    auto baseColorTexture = loadMaterialTexture(
        aiMat,
        aiTextureType_DIFFUSE,
        "diffuse"
        );

    if (baseColorTexture)
    {
        material->SetTexture(
            TextureType::BaseColor,
            baseColorTexture
            );
    }

    // Cache the material so other meshes can share it.
    materials[materialIndex] = material;

    return material;
}

std::shared_ptr<Texture> Model::loadMaterialTexture(
    aiMaterial* mat,
    aiTextureType type,
    const char* typeName)
{
    if (mat->GetTextureCount(type) == 0)
    {
        return nullptr;
    }

    aiString str;

    if (mat->GetTexture(type, 0, &str) != AI_SUCCESS)
    {
        return nullptr;
    }

    std::filesystem::path texturePath(str.C_Str());

    if (texturePath.is_relative())
    {
        texturePath = std::filesystem::path(directory) / texturePath;
    }

    std::string filename = texturePath.string();

    return std::make_shared<Texture>(
        gl,
        filename.c_str(),
        typeName,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE
        );
}

void Model::DrawDepth() { for (auto& m : meshes) m->DrawDepth(); }