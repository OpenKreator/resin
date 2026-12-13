#ifndef VBO_H
#define VBO_H

#include <QOpenGLFunctions_3_3_Core>
#include <../include/glm/glm.hpp>
#include <vector>

struct Vertex
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 color;
    glm::vec2 texUV;
    glm::vec3 tangent;
    glm::vec3 bitangent;
};

class VBO
{
public:
    VBO(QOpenGLFunctions_3_3_Core* gl, std::vector<Vertex>& vertices);

    ~VBO();

    void Bind();
    void Unbind();
    void Delete();

    unsigned int id;

private:
    QOpenGLFunctions_3_3_Core* gl;
};

#endif // VBO_H
