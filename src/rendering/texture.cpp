#include "../Include/resin/rendering/texture.h"
#include <iostream>
#include <QImage>

// Move constructor (Lets images be handed from one object to another)
Texture::Texture(Texture&& other) noexcept
    : id(other.id), unit(other.unit), type(other.type), gl(other.gl)
{
    other.id = 0;   // the old object no longer owns the GL texture
}

// texture.cpp
Texture::Texture(QOpenGLFunctions_3_3_Core* gl, const QImage& image, const char* texType, GLuint slot)
    : id(0), unit(slot), type(texType), gl(gl)
{
    const QImage pixels = image.mirrored().convertToFormat(QImage::Format_RGBA8888);

    gl->glGenTextures(1, &id);
    gl->glActiveTexture(GL_TEXTURE0 + slot);
    gl->glBindTexture(GL_TEXTURE_2D, id);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, pixels.width(), pixels.height(), 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, pixels.constBits());
    gl->glGenerateMipmap(GL_TEXTURE_2D);
    gl->glBindTexture(GL_TEXTURE_2D, 0);
}

GLuint Texture::CreateDefaultTexture(
    QOpenGLFunctions_3_3_Core* gl,
    unsigned char r,
    unsigned char g,
    unsigned char b)
{
    GLuint textureID;

    gl->glGenTextures(1, &textureID);
    gl->glBindTexture(GL_TEXTURE_2D, textureID);

    unsigned char pixel[] = { r, g, b, 255 };

    gl->glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        1,
        1,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        pixel
        );

    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    gl->glBindTexture(GL_TEXTURE_2D, 0);

    return textureID;
}

Texture& Texture::operator=(Texture&& other) noexcept
{
    if (this != &other)
    {
        Delete();
        id = other.id;
        unit = other.unit;
        type = other.type;
        gl = other.gl;
        other.id = 0;
    }
    return *this;
}

Texture::Texture(QOpenGLFunctions_3_3_Core* gl, const char* image_path, const char* texType, GLuint slot, GLenum format, GLenum pixelType)
    : id(0), unit(slot), gl(gl)
{
    type = texType;

    int widthImg, heightImg, numColCh;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* bytes = stbi_load(image_path, &widthImg, &heightImg, &numColCh, 0);

    if (!bytes)
    {
        std::cerr << "Failed to load texture: "
                  << image_path << std::endl;

        std::cerr << "Reason: "
                  << stbi_failure_reason() << std::endl;

        return;
    }

    gl->glGenTextures(1, &id);
    gl->glActiveTexture(GL_TEXTURE0 + slot);
    unit = slot;
    gl->glBindTexture(GL_TEXTURE_2D, id);

    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    if (QOpenGLContext::currentContext()->hasExtension(
            QByteArrayLiteral("GL_EXT_texture_filter_anisotropic")))
    {
        GLfloat maxAnisotropy = 0.0f;

        gl->glGetFloatv(
            GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT,
            &maxAnisotropy
            );

        gl->glTexParameterf(
            GL_TEXTURE_2D,
            GL_TEXTURE_MAX_ANISOTROPY_EXT,
            maxAnisotropy
            );
    }

    gl->glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // Check and change image color channel based on how many they have
    GLenum fmt;
    if (numColCh == 4)      fmt = GL_RGBA;
    else if (numColCh == 3) fmt = GL_RGB;
    else                    fmt = GL_RED;

    // Set color channel
    gl->glTexImage2D(GL_TEXTURE_2D, 0, fmt, widthImg, heightImg, 0, fmt, GL_UNSIGNED_BYTE, bytes);
    gl->glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(bytes);
    glBindTexture(GL_TEXTURE_2D, 0);
}

Texture::~Texture()
{
    Delete();
}

void Texture::texUnit(Shader& shader, const char* uniform, GLuint unit)
{
    unsigned int texUni = gl->glGetUniformLocation(shader.id, uniform);
    shader.Activate();
    gl->glUniform1i(texUni, unit);
}

void Texture::Bind()
{
    gl->glActiveTexture(GL_TEXTURE0 + unit);
    gl->glBindTexture(GL_TEXTURE_2D, id);
}

void Texture::Unbind()
{
    gl->glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::Delete()
{
    if (id != 0)
    {
        gl->glDeleteTextures(1, &id);
        id = 0;
    }
}