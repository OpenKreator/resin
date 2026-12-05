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

    Model(QOpenGLFunctions_3_3_Core* gl, const std::string& path) : gl(gl)
    {
        loadModel(path);
    }

    // Calls draw for each mesh in the model respectfully
    void Draw(Shader& shader, Camera& camera);

    QOpenGLFunctions_3_3_Core* gl;

private:
    // Model data
    vector<std::unique_ptr<Mesh>> meshes;
    string directory;

    void loadModel(string path);
    void processNode(aiNode *node, const aiScene *scene);
    std::unique_ptr<Mesh> processMesh(aiMesh* mesh, const aiScene* scene);
    vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type, string typeName);
};

#endif // MODEL_H
