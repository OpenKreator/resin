#include "../include/resin/rendering/glwidget.h"

#include <iostream>
#include "../include/resin/rendering/model/mesh.h"

GLWidget::GLWidget(QWidget* parent)
    : QOpenGLWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    timer = new QTimer(this);

    connect(timer, &QTimer::timeout, this, QOverload<>::of(&GLWidget::update));

    timer->start(16); // Approximately 60 FPS
}

GLWidget::~GLWidget()
{
    makeCurrent();

    models.clear();
    light.reset();

    delete shader;
    delete lightShader;
    delete camera;

    doneCurrent();
}

void GLWidget::resizeGL(int w, int h){
    glViewport(0,0,w,h);

    if (camera)
    {
        camera->Resize(w,h);
    }
}

void GLWidget::LoadModel(const std::string& path, std::shared_ptr<Material> material)
{
    const bool wasCurrent = (QOpenGLContext::currentContext() == context());
    if (!wasCurrent) makeCurrent();

    try
    {
        models.push_back(std::make_unique<Model>(
            static_cast<QOpenGLFunctions_3_3_Core*>(this),
            path.c_str(),
            material));
    }
    catch (const std::exception& e)
    {
        std::cerr << "Failed to load model: " << e.what() << std::endl;
    }

    if (!wasCurrent) doneCurrent();
    update();
}

void GLWidget::initializeGL()
{
    // Initalize open gl functions (QOpenGLFunctions_3_3_Core)
    initializeOpenGLFunctions();

    QOpenGLFunctions_3_3_Core* gl =
        static_cast<QOpenGLFunctions_3_3_Core*>(this);

    std::cout << "OpenGL Version: "
              << glGetString(GL_VERSION) << std::endl;

    std::cout << "GLSL Version: "
              << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

    // Clear color
    // glClearColor(0.07f, 0.13f, 0.17f, 1);
    glClearColor(0, 0, 0, 1);

    std::string parentDir = std::string(TEXTURE_DIR) + "/";
    auto floorTexture = std::make_shared<Texture>(gl, (parentDir + "planks.png").c_str(), "diffuse", 0,  GL_RGBA, GL_UNSIGNED_BYTE);

    // Textures
    auto floorMaterial = std::make_shared<Material>();
    floorMaterial->name = "Floor";
    floorMaterial->baseColor = glm::vec4(1.0f);
    floorMaterial->metallic = 0.0f;
    floorMaterial->roughness = 1.0f;
    //floorMaterial->SetTexture(TextureType::BaseColor, floorTexture);

    auto sphereMaterial = std::make_shared<Material>();
    sphereMaterial->name = "Sphere";
    sphereMaterial->baseColor = glm::vec4(1.0f);
    sphereMaterial->metallic = 0.0f;
    sphereMaterial->roughness = 0.0f;

    auto testMaterial = std::make_shared<Material>();
    testMaterial->name = "PBR Test Material";
    testMaterial->baseColor = glm::vec4(1.0f);
    testMaterial->metallic = 1.0f;
    testMaterial->roughness = 0.8f;
    auto baseTexture = std::make_shared<Texture>(gl, (parentDir + "basecolor.png").c_str(), "basecolor", 0, GL_RGBA, GL_UNSIGNED_BYTE);
    //auto metallicTexture = std::make_shared<Texture>(gl, (parentDir + "metallic.png").c_str(), "metallic", 1, GL_RED, GL_UNSIGNED_BYTE);
    auto roughnessTexture = std::make_shared<Texture>(gl, (parentDir + "roughness.png").c_str(), "roughness", 2, GL_RED, GL_UNSIGNED_BYTE);
    auto normalTexture  = std::make_shared<Texture>(gl, (parentDir + "normal.png").c_str(), "normal", 3, GL_RGB, GL_UNSIGNED_BYTE);
    testMaterial->SetTexture(TextureType::BaseColor, baseTexture);
    //testMaterial->SetTexture(TextureType::Metallic, metallicTexture);
    testMaterial->SetTexture(TextureType::Roughness, roughnessTexture);
    testMaterial->SetTexture(TextureType::Normal, normalTexture);

    // Mesh
    shader = new Shader(gl, "default.vert", "default.frag");

    // Light
    lightShader = new Shader(gl, "light.vert", "light.frag");
    std::vector<Vertex> lightVerts;
    std::vector<GLuint> lightInd;
    auto lightMaterial = std::make_shared<Material>();
    lightMaterial->name = "Light";
    lightMaterial->baseColor = glm::vec4(1.0f);
    light = std::make_unique<Mesh>(gl, lightVerts, lightInd, lightMaterial);

    // We create a light color here
    glm::vec4 lightColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);

    // Light objecr and transformations
    glm::vec3 lightPos = glm::vec3(0.5f, 0.5f, 0.5f);
    glm::mat4 lightModel = glm::mat4(1.0f);
    lightModel = glm::translate(lightModel, lightPos);

    glm::vec3 pyramidPos = glm::vec3(0.0f);
    glm::mat4 pyramidModel = glm::mat4(1.0f);
    pyramidModel = glm::translate(pyramidModel, pyramidPos);

    // Shader and setup
    lightShader->Activate();
    glUniformMatrix4fv(glGetUniformLocation(lightShader->id, "model"), 1, GL_FALSE, glm::value_ptr(lightModel));
    glUniform4f(glGetUniformLocation(lightShader->id, "lightColor"), lightColor.x, lightColor.y, lightColor.z, lightColor.w);
    shader->Activate();
    glUniformMatrix4fv(glGetUniformLocation(shader->id, "model"), 1, GL_FALSE, glm::value_ptr(pyramidModel));
    glUniform4f(glGetUniformLocation(shader->id, "lightColor"), lightColor.x, lightColor.y, lightColor.z, lightColor.w);
    glUniform3f(glGetUniformLocation(shader->id, "lightPos"), lightPos.x, lightPos.y, lightPos.z);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    camera = new Camera(this, 800, 800, glm::vec3(0.0f, 0.0f, 2.0f));

    //LoadModel(std::string(MODELS_DIR) + "/sphere.obj", testMaterial);
    //LoadModel(std::string(MODELS_DIR) + "/platform.obj", floorMaterial);

    // Depth
    depthShader = new Shader(gl, "shadow.vert", "shadow.frag");
    gl->glActiveTexture(GL_TEXTURE4);
    gl->glGenTextures(1, &shadowTex);
    gl->glBindTexture(GL_TEXTURE_2D, shadowTex);
    gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, shadowSize, shadowSize,
                     0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const float border[] = {1, 1, 1, 1};              // outside the map = lit
    gl->glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    // Hardware depth compare + free 2x2 bilinear PCF
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);

    gl->glGenFramebuffers(1, &shadowFBO);
    gl->glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowTex, 0);
    gl->glDrawBuffer(GL_NONE);
    gl->glReadBuffer(GL_NONE);
    if (gl->glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "Shadow FBO incomplete\n";
    gl->glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject()); // NOT 0 in Qt

    // Sampler lives on unit 4 (your textures use 0-3)
    shader->Activate();
    gl->glUniform1i(gl->glGetUniformLocation(shader->id, "shadowMap"), 4);
    gl->glUniform3fv(gl->glGetUniformLocation(shader->id, "lightDir"), 1, glm::value_ptr(lightDir));
    gl->glActiveTexture(GL_TEXTURE0);

    gl->glGenSamplers(1, &shadowSampler);
    gl->glSamplerParameteri(shadowSampler, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl->glSamplerParameteri(shadowSampler, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl->glSamplerParameteri(shadowSampler, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    gl->glSamplerParameteri(shadowSampler, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    gl->glSamplerParameterfv(shadowSampler, GL_TEXTURE_BORDER_COLOR, border);
    gl->glSamplerParameteri(shadowSampler, GL_TEXTURE_COMPARE_MODE, GL_NONE);

    shader->Activate();
    gl->glUniform1i(gl->glGetUniformLocation(shader->id, "shadowDepth"), 8);

    ibl = std::make_unique<IBL>(gl);
    ibl->Load(std::string(TEXTURE_DIR) + "/studio.hdr", defaultFramebufferObject());

    shader->Activate();
    gl->glUniform1i(gl->glGetUniformLocation(shader->id, "irradianceMap"), 5);
    gl->glUniform1i(gl->glGetUniformLocation(shader->id, "prefilterMap"),  6);
    gl->glUniform1i(gl->glGetUniformLocation(shader->id, "brdfLUT"),       7);
    gl->glUniform1f(gl->glGetUniformLocation(shader->id, "prefilterMaxLod"), IBL::MaxPrefilterLod);
    gl->glUniform1f(gl->glGetUniformLocation(shader->id, "envIntensity"), 0.1f);
}

void GLWidget::paintGL()
{
    // ---- light matrix ----
    glm::vec3 center(0.0f);
    glm::vec3 up = std::abs(lightDir.y) > 0.99f ? glm::vec3(1,0,0) : glm::vec3(0,1,0);
    glm::mat4 lightView = glm::lookAt(center + lightDir * shadowRadius * 2.0f, center, up);
    glm::mat4 lightProj = glm::ortho(-shadowRadius, shadowRadius,
                                     -shadowRadius, shadowRadius,
                                     0.1f, shadowRadius * 10.0f);
    lightSpace = lightProj * lightView;

    // ---- shadow pass ----
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glViewport(0, 0, shadowSize, shadowSize);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 4.0f);               // slope-scaled bias

    depthShader->Activate();
    glUniformMatrix4fv(glGetUniformLocation(depthShader->id, "lightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpace));
    glm::mat4 identity(1.0f);
    glUniformMatrix4fv(glGetUniformLocation(depthShader->id, "model"), 1, GL_FALSE, glm::value_ptr(identity));
    for (auto& m : models) m->DrawDepth();

    glDisable(GL_POLYGON_OFFSET_FILL);

    // ---- main pass ----
    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    const qreal dpr = devicePixelRatioF();
    glViewport(0, 0, int(width() * dpr), int(height() * dpr));
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    shader->Activate();
    glUniformMatrix4fv(glGetUniformLocation(shader->id, "lightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpace));
    glUniform1f(glGetUniformLocation(shader->id, "shadowTexelWorld"), (2.0f * shadowRadius) / shadowSize);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, shadowTex);
    glActiveTexture(GL_TEXTURE0);

    glActiveTexture(GL_TEXTURE8);
    glBindTexture(GL_TEXTURE_2D, shadowTex);
    glBindSampler(8, shadowSampler);
    glActiveTexture(GL_TEXTURE0);

    glUniform1f(glGetUniformLocation(shader->id, "lightTan"), tanf(glm::radians(lightAngleDeg)));
    glUniform1f(glGetUniformLocation(shader->id, "lightDepthRange"), shadowRadius * 4.0f - 0.1f);
    glUniform1f(glGetUniformLocation(shader->id, "orthoWidth"), 2.0f * shadowRadius);

    camera->UpdateMatrix(25.0f, 0.1f, 100.0f);
    ibl->Bind(5, 6, 7);
    light->Draw(*lightShader, *camera);
    for (auto& m : models) m->Draw(*shader, *camera);

    background.intensity = 0.2f;
    background.blur      = 0.9f;
    background.opacity   = 0.5f;
    background.color     = glm::vec3(0.0f);

    ibl->DrawSkybox(camera->view, camera->projection, background);
}

void GLWidget::keyPressEvent(QKeyEvent* event)
{
    keys.insert(event->key());
}

void GLWidget::keyReleaseEvent(QKeyEvent* event)
{
    keys.remove(event->key());
}

void GLWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        mouseLook = true;
        setCursor(Qt::BlankCursor);
        QCursor::setPos(mapToGlobal(rect().center()));
    }
}

void GLWidget::mouseMoveEvent(QMouseEvent*)
{
    if (!mouseLook)
        return;

    const QPoint globalCenter = mapToGlobal(rect().center());
    const QPoint delta = QCursor::pos() - globalCenter;

    if (delta.isNull())   // stale or warp-generated event
        return;

    camera->MouseInputs(delta.x(), delta.y());
    QCursor::setPos(globalCenter);
}

void GLWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        mouseLook = false;

        unsetCursor();
    }
}

void GLWidget::wheelEvent(QWheelEvent* event)
{
    float scroll = event->angleDelta().y() / 120.0f;

    camera->MouseScroll(scroll);

    update();
}
