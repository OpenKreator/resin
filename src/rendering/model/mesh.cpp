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

    VAO.LinkAttrib(0, 3, GL_FLOAT, false, sizeof(Vertex), offsetof(Vertex, position));
    VAO.LinkAttrib(1, 3, GL_FLOAT, false, sizeof(Vertex), offsetof(Vertex, normal));
    VAO.LinkAttrib(2, 3, GL_FLOAT, false, sizeof(Vertex), offsetof(Vertex, color));
    VAO.LinkAttrib(3, 2, GL_FLOAT, false, sizeof(Vertex), offsetof(Vertex, texUV));
    VAO.LinkAttrib(4, 3, GL_FLOAT, false, sizeof(Vertex), offsetof(Vertex, tangent));
    VAO.LinkAttrib(5, 3, GL_FLOAT, false, sizeof(Vertex), offsetof(Vertex, bitangent));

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
    bool hasMetallicTexture = false;
    bool hasRoughnessTexture = false;
    bool hasNormalTexture = false;

    if (material)
    {
        baseColor = material->baseColor;
        metallic = material->metallic;
        roughness = material->roughness;

        // Base color texture
        auto baseColorTexture = material->GetTexture(TextureType::BaseColor);
        if (baseColorTexture)
        {
            baseColorTexture->texUnit(shader, "diffuse0", 0);
            baseColorTexture->Bind();
            hasBaseColorTexture = true;
        }

        auto metallicTexture = material->GetTexture(TextureType::Metallic);
        if (metallicTexture)
        {
            metallicTexture->texUnit(shader, "metallic0", 1);
            metallicTexture->Bind();
            hasMetallicTexture = true;
        }

        auto roughnessTexture = material->GetTexture(TextureType::Roughness);
        if (roughnessTexture)
        {
            roughnessTexture->texUnit(shader, "roughness0", 2);
            roughnessTexture->Bind();
            hasRoughnessTexture = true;
        }

        auto normalTexture = material->GetTexture(TextureType::Normal);
        if (normalTexture)
        {
            normalTexture->texUnit(shader, "normal0", 3);
            normalTexture->Bind();
            hasNormalTexture = true;
        }
    }

    // Material uniforms
    auto setFloat = [&](const char* name, float value)
    {
        GLint loc = gl->glGetUniformLocation(shader.id, name);
        if (loc >= 0)
            gl->glUniform1f(loc, value);
    };

    auto setInt = [&](const char* name, int value)
    {
        GLint loc = gl->glGetUniformLocation(shader.id, name);
        if (loc >= 0)
            gl->glUniform1i(loc, value);
    };

    GLint colorLoc =
        gl->glGetUniformLocation(shader.id, "materialColor");

    if (colorLoc >= 0)
    {
        gl->glUniform4f(
            colorLoc,
            baseColor.r,
            baseColor.g,
            baseColor.b,
            baseColor.a
            );
    }

    setFloat("metallic", metallic);
    setFloat("roughness", roughness);
    setFloat("ao", material ? material->ao : 1.0f);
    setFloat("opacity", material ? material->opacity : 1.0f);

    setInt("hasDiffuseTexture", hasBaseColorTexture ? 1 : 0);
    setInt("hasMetallicTexture", hasMetallicTexture ? 1 : 0);
    setInt("hasRoughnessTexture", hasRoughnessTexture ? 1 : 0);
    setInt("hasNormalTexture", hasNormalTexture ? 1 : 0);

    GLint camLoc = gl->glGetUniformLocation(shader.id, "camPos");
    if (camLoc >= 0)
        gl->glUniform3f(camLoc, camera.Position.x, camera.Position.y, camera.Position.z);

    camera.Matrix(shader, "camMatrix");

    gl->glDrawElements(
        GL_TRIANGLES,
        static_cast<GLsizei>(indices.size()),
        GL_UNSIGNED_INT,
        nullptr
        );

    VAO.Unbind();
}

void Mesh::DrawDepth()
{
    VAO.Bind();
    gl->glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, nullptr);
    VAO.Unbind();
}