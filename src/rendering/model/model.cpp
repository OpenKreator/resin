#include "../include/resin/rendering/model/model.h"

#include <filesystem>

void Model::Draw(Shader& shader, Camera& camera)
{
    for(unsigned int i = 0; i < meshes.size(); i++)
        meshes[i]->Draw(shader, camera);
}

void Model::loadModel(string path)
{
    // Initialize an importer and add prefs
    Assimp::Importer import;
    const aiScene *scene = import.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs);

    if(!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
    {
        cout << "ERROR::ASSIMP::" << import.GetErrorString() << endl;
        return;
    }
    else {
        cout << "SUCESS::ASSIMP" << endl;
    }
    directory = path.substr(0, path.find_last_of('/'));
    processNode(scene->mRootNode, scene);
}

void Model::processNode(aiNode *node, const aiScene *scene)
{
    // process all the node's meshes (if any)
    for(unsigned int i = 0; i < node->mNumMeshes; i++)
    {
        aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.push_back(processMesh(mesh, scene));
    }
    // then do the same for each of its children
    for(unsigned int i = 0; i < node->mNumChildren; i++)
    {
        processNode(node->mChildren[i], scene);
    }
}

std::unique_ptr<Mesh> Model::processMesh(
    aiMesh* mesh,
    const aiScene* scene)
{
    vector<Vertex> vertices;
    vector<unsigned int> indices;
    vector<Texture> textures;

    // Mesh material color
    glm::vec4 diffuseColor(0.7f, 0.7f, 0.7f, 1.0f);

    for(unsigned int i = 0; i < mesh->mNumVertices; i++)
    {
        Vertex vertex;

        // process vertex positions, normals and texture coordinates
        glm::vec3 vector;
        vector.x = mesh->mVertices[i].x;
        vector.y = mesh->mVertices[i].y;
        vector.z = mesh->mVertices[i].z;
        vertex.position = vector;

        vector.x = mesh->mNormals[i].x;
        vector.y = mesh->mNormals[i].y;
        vector.z = mesh->mNormals[i].z;
        vertex.normal = vector;

        if(mesh->mTextureCoords[0]) // does the mesh contain texture coordinates?
        {
            glm::vec2 vec;
            vec.x = mesh->mTextureCoords[0][i].x;
            vec.y = mesh->mTextureCoords[0][i].y;
            vertex.texUV = vec;
        }
        else
            vertex.texUV = glm::vec2(0.0f, 0.0f);

        vertices.push_back(vertex);
    }

    // process indices
    for(unsigned int i = 0; i < mesh->mNumFaces; i++)
    {
        aiFace face = mesh->mFaces[i];
        for(unsigned int j = 0; j < face.mNumIndices; j++)
            indices.push_back(face.mIndices[j]);
    }

    // process material
    if (mesh->mMaterialIndex < scene->mNumMaterials)
    {
        aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

        // Get diffuse color
        aiColor4D color;

        if (aiGetMaterialColor(
                material,
                AI_MATKEY_COLOR_DIFFUSE,
                &color
                ) == AI_SUCCESS)
        {
            diffuseColor = glm::vec4(
                color.r,
                color.g,
                color.b,
                color.a
                );
        }

        // Load diffuse textures
        vector<Texture> diffuseMaps = loadMaterialTextures(
            material,
            aiTextureType_DIFFUSE,
            "diffuse"
            );

        textures.insert(
            textures.end(),
            std::make_move_iterator(diffuseMaps.begin()),
            std::make_move_iterator(diffuseMaps.end())
            );

        // Load specular textures
        vector<Texture> specularMaps = loadMaterialTextures(
            material,
            aiTextureType_SPECULAR,
            "specular"
            );

        textures.insert(
            textures.end(),
            std::make_move_iterator(specularMaps.begin()),
            std::make_move_iterator(specularMaps.end())
            );
    }

    return std::make_unique<Mesh>(gl, vertices, indices, std::move(textures), diffuseColor);
}

vector<Texture> Model::loadMaterialTextures(
    aiMaterial* mat,
    aiTextureType type,
    string typeName)
{
    vector<Texture> textures;

    for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
    {
        aiString str;
        mat->GetTexture(type, i, &str);

        std::filesystem::path texturePath(str.C_Str());

        if (texturePath.is_relative())
        {
            texturePath = std::filesystem::path(directory) / texturePath;
        }

        std::string filename = texturePath.string();

        Texture texture(
            gl,
            filename.c_str(),
            typeName.c_str(),
            i,
            GL_RGBA,
            GL_UNSIGNED_BYTE
            );

        textures.push_back(std::move(texture));
    }

    return textures;
}