#ifndef MODEL_H
#define MODEL_H

#include <assimp/Importer.hpp>
#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "../Include/resin/rendering/model/mesh.h"
#include <vector>
#include <iostream>
#include <memory>

using namespace std;

class Model
{
public:

    Model(QOpenGLFunctions_3_3_Core* gl, const std::string& path, std::shared_ptr<Material> overrideMaterial = nullptr) : gl(gl), overrideMaterial(std::move(overrideMaterial))
    {
        loadModel(path);
    }

    // Calls draw for each mesh in the model respectfully
    void Draw(Shader& shader, Camera& camera);
    void DrawDepth();

    QOpenGLFunctions_3_3_Core* gl;

    const std::vector<std::unique_ptr<Mesh>>& Meshes() const { return meshes; }

private:
    // Model data
    vector<std::unique_ptr<Mesh>> meshes;

    // One shared Material for each Assimp material index
    std::vector<std::shared_ptr<Material>> materials;
    std::shared_ptr<Material> overrideMaterial;

    string directory;

    void loadModel(const std::string& path);
    void processNode(aiNode *node, const aiScene *scene);
    std::unique_ptr<Mesh> processMesh(aiMesh* mesh, const aiScene* scene);
    std::shared_ptr<Material> processMaterial(aiMaterial* material, unsigned int materialIndex);
    std::shared_ptr<Texture> loadMaterialTexture(aiMaterial* material, aiTextureType type, const char* typeName);
};

#endif // MODEL_H
