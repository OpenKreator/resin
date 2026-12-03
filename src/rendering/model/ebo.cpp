#include "../include/resin/rendering/model/ebo.h"

EBO::EBO(QOpenGLFunctions_3_3_Core* gl, std::vector<GLuint>& indices) : id(0), gl(gl)
{
    gl->glGenBuffers(1, &id);
    gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id);
    gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
}

EBO::~EBO()
{
    Delete();
}

void EBO::Bind()
{
    gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id);
}

void EBO::Unbind()
{
    gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void EBO::Delete()
{
    if (id != 0)
    {
        gl->glDeleteBuffers(1, &id);
        id = 0;
    }
}