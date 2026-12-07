#include "../include/resin/rendering/model/mesh.h"

Mesh::Mesh(
    QOpenGLFunctions_3_3_Core* gl, std::vector<Vertex>& vertices, std::vector<GLuint>& indices, std::vector<Texture> textures, glm::vec4 diffuseColor) : gl(gl),
    vertices(vertices),
    indices(indices),
    textures(std::move(textures)),
    diffuseColor(diffuseColor),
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
    // Don't unbind the EBO while the VAO is bound. Causes errors XD
}

Mesh::~Mesh() = default;

void Mesh::Draw(Shader& shader, Camera& camera)
{
    shader.Activate();
    VAO.Bind();

    gl->glUniform4f(
        gl->glGetUniformLocation(shader.id, "materialColor"),
        diffuseColor.r,
        diffuseColor.g,
        diffuseColor.b,
        diffuseColor.a
        );

    unsigned int numDiffuse = 0;
    unsigned int numSpecular = 0;
    bool hasDiffuseTexture = false;

    for (unsigned int i = 0; i < textures.size(); i++)
    {
        std::string type = textures[i].type;
        std::string num;

        if (type == "diffuse")
        {
            num = std::to_string(numDiffuse++);
            hasDiffuseTexture = true;
        }
        else if (type == "specular")
        {
            num = std::to_string(numSpecular++);
        }
        else
        {
            continue;
        }

        textures[i].texUnit(shader, (type + num).c_str(), i);
        textures[i].Bind();
    }

    gl->glUniform1i(
        gl->glGetUniformLocation(shader.id, "hasDiffuseTexture"),
        hasDiffuseTexture ? 1 : 0
        );

    gl->glUniform3f(gl->glGetUniformLocation(shader.id, "camPos"), camera.Position.x, camera.Position.y, camera.Position.z);
    camera.Matrix(shader, "camMatrix");

    // Draw the actual mesh
    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
}