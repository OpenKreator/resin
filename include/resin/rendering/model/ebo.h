#ifndef EBO_H
#define EBO_H

#include <QOpenGLFunctions_3_3_Core>
#include <vector>

class EBO
{
public:
    EBO(QOpenGLFunctions_3_3_Core* gl, std::vector<GLuint>& indices);

    ~EBO();

    void Bind();
    void Unbind();
    void Delete();

    unsigned int id;

private:
    QOpenGLFunctions_3_3_Core* gl;
};

#endif // EBO_H
