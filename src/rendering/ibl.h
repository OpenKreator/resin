#pragma once
#include <QOpenGLFunctions_3_3_Core>
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include "../Include/resin/rendering/shaderclass.h"

struct Background
{
    float intensity = 1.0f;
    float blur      = 0.0f;
    float opacity   = 1.0f;
    glm::vec3 color = glm::vec3(0.0f);
};


class IBL
{
public:
    static constexpr float MaxPrefilterLod = 4.0f;   // prefilter mips - 1

    explicit IBL(QOpenGLFunctions_3_3_Core* gl);
    ~IBL();   // needs a current GL context

    bool Load(const std::string& hdrPath, GLuint restoreFBO);
    void Bind(int irradianceUnit, int prefilterUnit, int brdfUnit);
    void DrawSkybox(const glm::mat4& view, const glm::mat4& proj, const Background& bg);

private:
    void BuildCube();
    GLuint MakeCubemap(int size, bool mips);
    void RenderFaces(Shader& s, GLuint cube, int mip);
    void DrawCube();

    QOpenGLFunctions_3_3_Core* gl;
    GLuint cubeVAO = 0, cubeVBO = 0, emptyVAO = 0, fbo = 0;
    GLuint envCube = 0, irradiance = 0, prefilter = 0, brdfLUT = 0;
    glm::mat4 captureProj;
    glm::mat4 captureViews[6];
    std::unique_ptr<Shader> equirectSh, irradianceSh, prefilterSh, brdfSh, skySh;
};