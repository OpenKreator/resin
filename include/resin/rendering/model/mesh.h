#ifndef MESH_H
#define MESH_H

#include <QOpenGLFunctions_3_3_Core>

#include "../include/resin/rendering/texture.h"
#include "../include/resin/rendering/camera.h"
#include "../include/resin/rendering/model/vbo.h"
#include "../include/resin/rendering/model/ebo.h"
#include "../include/resin/rendering/model/vao.h"

#include <memory>
#include <vector>

class Mesh
{
public:
    Mesh(
        QOpenGLFunctions_3_3_Core* gl,
        std::vector<Vertex>& vertices,
        std::vector<GLuint>& indices,
        std::vector<Texture> textures,
        glm::vec4 diffuseColor);

    ~Mesh();

    std::vector<Vertex> vertices;
    std::vector<GLuint> indices;
    std::vector<Texture> textures;

    glm::vec4 diffuseColor = glm::vec4(0.7f, 0.7f, 0.7f, 1.0f);

    VAO VAO;

    void Draw(Shader& shader, Camera& camera);

private:
    QOpenGLFunctions_3_3_Core* gl;

    std::unique_ptr<VBO> VBO;
    std::unique_ptr<EBO> EBO;
};

#endif // MESH_H