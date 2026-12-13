#include "../include/resin/rendering/model/mesh.h"

Mesh::Mesh(QOpenGLFunctions_3_3_Core* gl, std::vector<Vertex>& vertices, std::vector<GLuint>& indices, std::shared_ptr<Material> material) : gl(gl),
    vertices(vertices),
    indices(indices),
    material(std::move(material)),
    VAO(gl)
{
    VAO.Bind();

    VBO = std::make_unique<::VBO>(gl, this->vertices);
    EBO = std::make_unique<::EBO>(gl, this->indices);

    VAO.LinkAttrib(0, 3, GL_FLOAT, false, sizeof(Vertex), 0);
    VAO.LinkAttrib(1, 3, GL_FLOAT, false, sizeof(Vertex), 3 * sizeof(float));
    VAO.LinkAttrib(2, 3, GL_FLOAT, false, sizeof(Vertex), 6 * sizeof(float));
    VAO.LinkAttrib(3, 2, GL_FLOAT, false, sizeof(Vertex), 9 * sizeof(float));

    VAO.Unbind();
    VBO->Unbind();
}

Mesh::~Mesh() = default;

void Mesh::Draw(Shader& shader, Camera& camera)
{
    shader.Activate();
    VAO.Bind();

    // Defaults in case this mesh has no material.
    glm::vec4 baseColor(1.0f);
    float metallic = 0.0f;
    float roughness = 0.5f;

    bool hasBaseColorTexture = false;

    if (material)
    {
        baseColor = material->baseColor;
        metallic = material->metallic;
        roughness = material->roughness;

        // Base color texture uses texture unit 0.
        auto baseColorTexture =
            material->GetTexture(TextureType::BaseColor);

        if (baseColorTexture)
        {
            baseColorTexture->texUnit(
                shader,
                "diffuse0",
                0
                );

            baseColorTexture->Bind();

            hasBaseColorTexture = true;
        }
    }

    // Material uniforms.
    GLint location = gl->glGetUniformLocation(
        shader.id,
        "materialColor"
        );

    if (location >= 0)
    {
        gl->glUniform4f(
            location,
            baseColor.r,
            baseColor.g,
            baseColor.b,
            baseColor.a
            );
    }

    location = gl->glGetUniformLocation(shader.id, "metallic");

    if (location >= 0)
    {
        gl->glUniform1f(location, metallic);
    }

    location = gl->glGetUniformLocation(shader.id, "roughness");

    if (location >= 0)
    {
        gl->glUniform1f(location, roughness);
    }

    // Tell the fragment shader whether a base color texture exists.
    location = gl->glGetUniformLocation(
        shader.id,
        "hasDiffuseTexture"
        );

    if (location >= 0)
    {
        gl->glUniform1i(
            location,
            hasBaseColorTexture ? 1 : 0
            );
    }

    // Camera position for lighting calculations.
    location = gl->glGetUniformLocation(shader.id, "camPos");

    if (location >= 0)
    {
        gl->glUniform3f(
            location,
            camera.Position.x,
            camera.Position.y,
            camera.Position.z
            );
    }

    camera.Matrix(shader, "camMatrix");

    gl->glDrawElements(
        GL_TRIANGLES,
        static_cast<GLsizei>(indices.size()),
        GL_UNSIGNED_INT,
        nullptr
        );

    VAO.Unbind();
}