#ifndef MESH_H
#define MESH_H

#include <QOpenGLFunctions_3_3_Core>

#include "../include/resin/rendering/texture.h"
#include "../include/resin/rendering/camera.h"
#include "../include/resin/rendering/model/vbo.h"
#include "../include/resin/rendering/model/ebo.h"
#include "../include/resin/rendering/model/vao.h"

#include <vector>

#include "../material.h"
#include <memory>

class Mesh
{
public:
    Mesh(
        QOpenGLFunctions_3_3_Core* gl,
        std::vector<Vertex>& vertices,
        std::vector<GLuint>& indices,
        std::shared_ptr<Material> material); // Use material instead of difused color or materials

    ~Mesh();

    // Geometry
    std::vector<Vertex> vertices;
    std::vector<GLuint> indices;

    // Material ref
    std::shared_ptr<Material> material;
    //glm::vec4 diffuseColor = glm::vec4(0.7f, 0.7f, 0.7f, 1.0f);

    VAO VAO;

    void Draw(Shader& shader, Camera& camera);
    void DrawDepth();

    const std::shared_ptr<Material>& GetMaterial() const { return material; }
    const std::vector<Vertex>& Vertices() const { return vertices; }
    const std::vector<GLuint>& Indices() const { return indices; }

private:
    QOpenGLFunctions_3_3_Core* gl;

    std::unique_ptr<VBO> VBO;
    std::unique_ptr<EBO> EBO;
};

#endif // MESH_H