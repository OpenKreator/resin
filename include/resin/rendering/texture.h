#ifndef TEXTURE_H
#define TEXTURE_H

#include <QOpenGLFunctions_3_3_Core>
#include<stb/stb_image.h>

#include "../include/resin/rendering/shaderclass.h"

class Texture
{
public:
    Texture(QOpenGLFunctions_3_3_Core* gl, const char* image, const char* texType, GLuint slot, GLenum format, GLenum pixelType);
    Texture(QOpenGLFunctions_3_3_Core* gl, const QImage& image, const char* texType, GLuint slot);

    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& o) noexcept;
    Texture& operator=(Texture&& o) noexcept;

    void texUnit(Shader& shader, const char* uniform, GLuint unit);

    GLuint CreateDefaultTexture(
        QOpenGLFunctions_3_3_Core* gl,
        unsigned char r,
        unsigned char g,
        unsigned char b);

    void Bind();
    void Unbind();
    void Delete();

    unsigned int id;
    unsigned int unit;
    const char* type;

private:
    QOpenGLFunctions_3_3_Core* gl;
};

#endif // TEXTURE_H
