#include "ibl.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stb/stb_image.h>

static const int ENV_SIZE = 1024, IRR_SIZE = 32, PREF_SIZE = 128, LUT_SIZE = 512, PREF_LEVELS = 5;

static void SetMat4(QOpenGLFunctions_3_3_Core* gl, Shader& s, const char* n, const glm::mat4& m)
{ gl->glUniformMatrix4fv(gl->glGetUniformLocation(s.id, n), 1, GL_FALSE, glm::value_ptr(m)); }

IBL::IBL(QOpenGLFunctions_3_3_Core* gl) : gl(gl)
{
    BuildCube();
    captureProj = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);
    const glm::vec3 o(0.0f);
    captureViews[0] = glm::lookAt(o, glm::vec3( 1, 0, 0), glm::vec3(0,-1, 0));
    captureViews[1] = glm::lookAt(o, glm::vec3(-1, 0, 0), glm::vec3(0,-1, 0));
    captureViews[2] = glm::lookAt(o, glm::vec3( 0, 1, 0), glm::vec3(0, 0, 1));
    captureViews[3] = glm::lookAt(o, glm::vec3( 0,-1, 0), glm::vec3(0, 0,-1));
    captureViews[4] = glm::lookAt(o, glm::vec3( 0, 0, 1), glm::vec3(0,-1, 0));
    captureViews[5] = glm::lookAt(o, glm::vec3( 0, 0,-1), glm::vec3(0,-1, 0));
}

IBL::~IBL()
{
    gl->glDeleteTextures(1, &envCube);   gl->glDeleteTextures(1, &irradiance);
    gl->glDeleteTextures(1, &prefilter); gl->glDeleteTextures(1, &brdfLUT);
    gl->glDeleteBuffers(1, &cubeVBO);
    gl->glDeleteVertexArrays(1, &cubeVAO);
    gl->glDeleteVertexArrays(1, &emptyVAO);
}

void IBL::BuildCube()
{
    static const float v[] = {
                               -1, 1,-1, -1,-1,-1,  1,-1,-1,   1,-1,-1,  1, 1,-1, -1, 1,-1,
                               -1,-1, 1, -1,-1,-1, -1, 1,-1,  -1, 1,-1, -1, 1, 1, -1,-1, 1,
                               1,-1,-1,  1,-1, 1,  1, 1, 1,   1, 1, 1,  1, 1,-1,  1,-1,-1,
                               -1,-1, 1, -1, 1, 1,  1, 1, 1,   1, 1, 1,  1,-1, 1, -1,-1, 1,
                               -1, 1,-1,  1, 1,-1,  1, 1, 1,   1, 1, 1, -1, 1, 1, -1, 1,-1,
                               -1,-1,-1, -1,-1, 1,  1,-1,-1,   1,-1,-1, -1,-1, 1,  1,-1, 1 };

    gl->glGenVertexArrays(1, &cubeVAO);
    gl->glGenBuffers(1, &cubeVBO);
    gl->glBindVertexArray(cubeVAO);
    gl->glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    gl->glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    gl->glEnableVertexAttribArray(0);
    gl->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    gl->glBindVertexArray(0);

    gl->glGenVertexArrays(1, &emptyVAO);   // core profile needs a VAO even for vertex-id-only draws
}

void IBL::DrawCube()
{
    gl->glBindVertexArray(cubeVAO);
    gl->glDrawArrays(GL_TRIANGLES, 0, 36);
    gl->glBindVertexArray(0);
}

GLuint IBL::MakeCubemap(int size, bool mips)
{
    GLuint t;
    gl->glGenTextures(1, &t);
    gl->glBindTexture(GL_TEXTURE_CUBE_MAP, t);
    for (int i = 0; i < 6; ++i)
        gl->glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB16F, size, size, 0, GL_RGB, GL_FLOAT, nullptr);
    gl->glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl->glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl->glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    gl->glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, mips ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    if (mips) gl->glGenerateMipmap(GL_TEXTURE_CUBE_MAP);   // allocates the mip chain
    return t;
}

void IBL::RenderFaces(Shader& s, GLuint cube, int mip)
{
    for (int i = 0; i < 6; ++i)
    {
        SetMat4(gl, s, "view", captureViews[i]);
        gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                   GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, cube, mip);
        gl->glClear(GL_COLOR_BUFFER_BIT);
        DrawCube();
    }
}

bool IBL::Load(const std::string& path, GLuint restoreFBO)
{
    int w, h, n;
    float* data = stbi_loadf(path.c_str(), &w, &h, &n, 3);   // not flipped; the shader flips v
    if (!data) { std::cerr << "IBL: failed to load " << path << "\n"; return false; }

    GLuint hdrTex;
    gl->glGenTextures(1, &hdrTex);
    gl->glBindTexture(GL_TEXTURE_2D, hdrTex);
    gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, w, h, 0, GL_RGB, GL_FLOAT, data);
    stbi_image_free(data);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    equirectSh   = std::make_unique<Shader>(gl, "cubemap.vert", "equirect.frag");
    irradianceSh = std::make_unique<Shader>(gl, "cubemap.vert", "irradiance.frag");
    prefilterSh  = std::make_unique<Shader>(gl, "cubemap.vert", "prefilter.frag");
    brdfSh       = std::make_unique<Shader>(gl, "brdf.vert",    "brdf.frag");
    skySh        = std::make_unique<Shader>(gl, "skybox.vert",  "skybox.frag");

    envCube    = MakeCubemap(ENV_SIZE, true);
    irradiance = MakeCubemap(IRR_SIZE, false);
    prefilter  = MakeCubemap(PREF_SIZE, true);

    gl->glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);   // hides seams between faces/mips
    gl->glDisable(GL_DEPTH_TEST);
    gl->glGenFramebuffers(1, &fbo);
    gl->glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    gl->glActiveTexture(GL_TEXTURE0);

    // 1) equirect -> cubemap
    equirectSh->Activate();
    gl->glUniform1i(gl->glGetUniformLocation(equirectSh->id, "equirect"), 0);
    SetMat4(gl, *equirectSh, "projection", captureProj);
    gl->glBindTexture(GL_TEXTURE_2D, hdrTex);
    gl->glViewport(0, 0, ENV_SIZE, ENV_SIZE);
    RenderFaces(*equirectSh, envCube, 0);
    gl->glBindTexture(GL_TEXTURE_CUBE_MAP, envCube);
    gl->glGenerateMipmap(GL_TEXTURE_CUBE_MAP);   // prefilter samples these to avoid fireflies

    // 2) irradiance
    irradianceSh->Activate();
    gl->glUniform1i(gl->glGetUniformLocation(irradianceSh->id, "environmentMap"), 0);
    SetMat4(gl, *irradianceSh, "projection", captureProj);
    gl->glViewport(0, 0, IRR_SIZE, IRR_SIZE);
    RenderFaces(*irradianceSh, irradiance, 0);

    // 3) prefiltered specular, one mip per roughness step
    prefilterSh->Activate();
    gl->glUniform1i(gl->glGetUniformLocation(prefilterSh->id, "environmentMap"), 0);
    gl->glUniform1f(gl->glGetUniformLocation(prefilterSh->id, "resolution"), float(ENV_SIZE));
    SetMat4(gl, *prefilterSh, "projection", captureProj);
    for (int mip = 0; mip < PREF_LEVELS; ++mip)
    {
        int size = PREF_SIZE >> mip;
        gl->glViewport(0, 0, size, size);
        gl->glUniform1f(gl->glGetUniformLocation(prefilterSh->id, "roughness"), float(mip) / (PREF_LEVELS - 1));
        RenderFaces(*prefilterSh, prefilter, mip);
    }

    // 4) BRDF LUT
    gl->glGenTextures(1, &brdfLUT);
    gl->glBindTexture(GL_TEXTURE_2D, brdfLUT);
    gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, LUT_SIZE, LUT_SIZE, 0, GL_RG, GL_FLOAT, nullptr);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, brdfLUT, 0);
    gl->glViewport(0, 0, LUT_SIZE, LUT_SIZE);
    gl->glClear(GL_COLOR_BUFFER_BIT);
    brdfSh->Activate();
    gl->glBindVertexArray(emptyVAO);
    gl->glDrawArrays(GL_TRIANGLES, 0, 3);
    gl->glBindVertexArray(0);

    if (gl->glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "IBL capture FBO incomplete\n";

    // cleanup / restore state
    gl->glBindFramebuffer(GL_FRAMEBUFFER, restoreFBO);
    gl->glDeleteFramebuffers(1, &fbo);
    gl->glDeleteTextures(1, &hdrTex);
    gl->glEnable(GL_DEPTH_TEST);
    return true;
}

void IBL::Bind(int irr, int pre, int lut)
{
    gl->glActiveTexture(GL_TEXTURE0 + irr); gl->glBindTexture(GL_TEXTURE_CUBE_MAP, irradiance);
    gl->glActiveTexture(GL_TEXTURE0 + pre); gl->glBindTexture(GL_TEXTURE_CUBE_MAP, prefilter);
    gl->glActiveTexture(GL_TEXTURE0 + lut); gl->glBindTexture(GL_TEXTURE_2D, brdfLUT);
    gl->glActiveTexture(GL_TEXTURE0);
}

void IBL::DrawSkybox(const glm::mat4& view, const glm::mat4& proj, const Background& bg)
{
    gl->glDepthFunc(GL_LEQUAL);
    skySh->Activate();
    SetMat4(gl, *skySh, "view", view);
    SetMat4(gl, *skySh, "projection", proj);
    gl->glUniform1i(gl->glGetUniformLocation(skySh->id, "environmentMap"), 0);
    gl->glUniform1f(gl->glGetUniformLocation(skySh->id, "bgIntensity"), bg.intensity);
    gl->glUniform1f(gl->glGetUniformLocation(skySh->id, "bgBlur"),      bg.blur);
    gl->glUniform1f(gl->glGetUniformLocation(skySh->id, "bgOpacity"),   bg.opacity);
    gl->glUniform3fv(gl->glGetUniformLocation(skySh->id, "bgColor"), 1, glm::value_ptr(bg.color));
    gl->glUniform1f(gl->glGetUniformLocation(skySh->id, "bgMaxLod"), std::log2(float(ENV_SIZE)));
    gl->glActiveTexture(GL_TEXTURE0);
    gl->glBindTexture(GL_TEXTURE_CUBE_MAP, envCube);
    DrawCube();
    gl->glDepthFunc(GL_LESS);
}