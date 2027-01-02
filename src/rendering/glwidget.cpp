#include "../include/resin/rendering/glwidget.h"

#include <iostream>
#include <QImageReader>
#include <algorithm>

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

    delete shader;
    delete debugShader;
    delete lightShader;
    delete camera;

    previewTextures.clear();
    glDeleteBuffers(1, &previewVBO);
    glDeleteBuffers(1, &previewEBO);
    glDeleteVertexArrays(1, &previewVAO);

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

    // Start up
    QOpenGLFunctions_3_3_Core* gl = static_cast<QOpenGLFunctions_3_3_Core*>(this);
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GLSL Version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

    // Clear color
    glClearColor(0, 0, 0, 1);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    // Initalize camera
    camera = new Camera(this, 800, 800, glm::vec3(0.0f, 0.0f, 2.0f));

    // Material
    auto defaultMaterial = std::make_shared<Material>();
    defaultMaterial->name = "default";
    defaultMaterial->baseColor = glm::vec4(1.0f);
    defaultMaterial->metallic = 0.0f;
    defaultMaterial->roughness = 1.0f;

    /// This is the material class and how to create a material
    /*
     * std::string parentDir = std::string(TEXTURE_DIR) + "/";
     *
    auto testMaterial = std::make_shared<Material>();
    testMaterial->name = "PBR Test Material";
    testMaterial->baseColor = glm::vec4(1.0f);
    testMaterial->metallic = 1.0f;
    testMaterial->roughness = 0.8f;
    auto baseTexture = std::make_shared<Texture>(gl, (parentDir + "basecolor.png").c_str(), "basecolor", 0, GL_RGBA, GL_UNSIGNED_BYTE);
    auto metallicTexture = std::make_shared<Texture>(gl, (parentDir + "metallic.png").c_str(), "metallic", 1, GL_RED, GL_UNSIGNED_BYTE);
    auto roughnessTexture = std::make_shared<Texture>(gl, (parentDir + "roughness.png").c_str(), "roughness", 2, GL_RED, GL_UNSIGNED_BYTE);
    auto normalTexture  = std::make_shared<Texture>(gl, (parentDir + "normal.png").c_str(), "normal", 3, GL_RGB, GL_UNSIGNED_BYTE);
    testMaterial->SetTexture(TextureType::BaseColor, baseTexture);
    testMaterial->SetTexture(TextureType::Metallic, metallicTexture);
    testMaterial->SetTexture(TextureType::Roughness, roughnessTexture);
    testMaterial->SetTexture(TextureType::Normal, normalTexture);
    */

    // Mesh
    shader = new Shader(gl, "default.vert", "default.frag");

    glm::vec3 objectPos = glm::vec3(0.0f);
    glm::mat4 objectModel = glm::mat4(1.0f);
    objectModel = glm::translate(objectModel, objectPos);

    // Shader and setup
    shader->Activate();
    glUniformMatrix4fv(glGetUniformLocation(shader->id, "model"), 1, GL_FALSE, glm::value_ptr(objectModel));
    glUniform4f(glGetUniformLocation(shader->id, "lightColor"), 1, 1, 1, 1);
    debugShader = new Shader(gl, "debug.vert", "debug.frag");
    debugShader->Activate();
    glUniformMatrix4fv(glGetUniformLocation(debugShader->id, "model"), 1, GL_FALSE, glm::value_ptr(objectModel));
    shader->Activate();
    LoadModel("C:/Users/Nate/Downloads/monkey.obj", defaultMaterial);
    if (onModelsChanged) onModelsChanged();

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

    Shader& active = viewMode == ViewMode::Lit ? *shader : *debugShader;
    if (viewMode != ViewMode::Lit)
    {
        debugShader->Activate();
        glUniform1i(glGetUniformLocation(debugShader->id, "viewMode"), static_cast<int>(viewMode));
    }
    for (auto& m : models) m->Draw(active, *camera);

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

std::vector<std::shared_ptr<Material>> GLWidget::Materials() const
{
    std::vector<std::shared_ptr<Material>> result;
    for (const auto& model : models)
        for (const auto& mesh : model->Meshes())
        {
            const auto& mat = mesh->GetMaterial();
            if (mat && std::find(result.begin(), result.end(), mat) == result.end())
                result.push_back(mat);
        }
    return result;
}

bool GLWidget::SetMaterialTexture(Material& mat, TextureType type, const std::string& path)
{
    if (!path.empty() && !QImageReader(QString::fromStdString(path)).canRead())
        return false;

    // Same order as TextureType: BaseColor, Normal, Metallic, Roughness
    const char* names[] = { "diffuse", "normal", "metallic", "roughness" };
    const GLuint units[] = { 0, 3, 1, 2 };               // must match Mesh::Draw
    const GLenum formats[] = { GL_RGBA, GL_RGB, GL_RED, GL_RED };
    const int i = static_cast<int>(type);

    makeCurrent();   // creating and deleting textures needs the context
    bool ok = true;
    try
    {
        std::shared_ptr<Texture> texture;
        if (!path.empty())
            texture = std::make_shared<Texture>(static_cast<QOpenGLFunctions_3_3_Core*>(this),
                                                path.c_str(), names[i], units[i],
                                                formats[i], GL_UNSIGNED_BYTE);
        mat.SetTexture(type, std::move(texture));
    }
    catch (...) { ok = false; }
    doneCurrent();
    update();
    return ok;
}

void GLWidget::BuildPreviewSphere()
{
    const int rings = 32, segments = 64;
    const float pi = 3.14159265f;
    std::vector<float> vertices;       // position, normal, uv, tangent, bitangent
    std::vector<GLuint> indices;

    for (int r = 0; r <= rings; ++r)
        for (int s = 0; s <= segments; ++s)
        {
            const float u = float(s) / segments, v = float(r) / rings;   // v = 0 at the bottom
            const float a = (u - 0.5f) * 2.0f * pi, b = v * pi;

            const glm::vec3 p(std::sin(b) * std::sin(a), -std::cos(b), std::sin(b) * std::cos(a));
            const glm::vec3 t(std::cos(a), 0.0f, -std::sin(a));
            const glm::vec3 bt(std::cos(b) * std::sin(a), std::sin(b), std::cos(b) * std::cos(a));

            vertices.insert(vertices.end(), { p.x, p.y, p.z,  p.x, p.y, p.z,  u * 2.0f, v,
                                             t.x, t.y, t.z,  bt.x, bt.y, bt.z });
        }

    for (int r = 0; r < rings; ++r)
        for (int s = 0; s < segments; ++s)
        {
            const GLuint i = r * (segments + 1) + s, up = i + segments + 1;
            indices.insert(indices.end(), { i, i + 1, up,  up, i + 1, up + 1 });
        }
    previewIndexCount = static_cast<GLsizei>(indices.size());

    glGenVertexArrays(1, &previewVAO);
    glGenBuffers(1, &previewVBO);
    glGenBuffers(1, &previewEBO);
    glBindVertexArray(previewVAO);
    glBindBuffer(GL_ARRAY_BUFFER, previewVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, previewEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

    // Same locations as default.vert (2, vertex color, is unused)
    const GLuint locations[] = { 0, 1, 3, 4, 5 };
    const int sizes[] = { 3, 3, 2, 3, 3 };
    size_t offset = 0;
    for (int i = 0; i < 5; ++i)
    {
        glEnableVertexAttribArray(locations[i]);
        glVertexAttribPointer(locations[i], sizes[i], GL_FLOAT, GL_FALSE, 14 * sizeof(float),
                              reinterpret_cast<void*>(offset * sizeof(float)));
        offset += sizes[i];
    }
    glBindVertexArray(0);
}

QImage GLWidget::RenderPreview(const MaterialLayer& layer, const Material& mat, int size)
{
    if (!shader || !ibl) return {};     // GL not set up yet

    const bool wasCurrent = (QOpenGLContext::currentContext() == context());
    if (!wasCurrent) makeCurrent();
    if (!previewVAO) BuildPreviewSphere();

    // Same order as TextureType: BaseColor, Normal, Metallic, Roughness
    const char* samplers[] = { "diffuse0", "normal0", "metallic0", "roughness0" };
    const char* flags[] = { "hasDiffuseTexture", "hasNormalTexture",
                           "hasMetallicTexture", "hasRoughnessTexture" };
    const GLuint units[] = { 0, 3, 1, 2 };

    glm::vec4 baseColor = mat.imported ? mat.imported->baseColor : mat.baseColor;
    float metallic = mat.imported ? mat.imported->metallic : mat.metallic;
    float roughness = mat.imported ? mat.imported->roughness : mat.roughness;
    const auto& imported = mat.imported ? mat.imported->textures : mat.textures;

    // Apply this layer's values and load its images (small cached copies)
    std::shared_ptr<QOpenGLTexture> images[TextureTypeCount];
    for (size_t i = 0; i < TextureTypeCount; ++i)
    {
        const SubLayer* top = layer.Top(i);
        if (!top) continue;

        const auto type = static_cast<TextureType>(i);

        if (top->NeedsComposite())
        {
            const auto& map = imported[i];
            const QColor under = UnderColor(type, baseColor, metallic, roughness, map != nullptr);
            const QImage image = CompositeChannel(*layer.channels[i],
                                                  map ? ReadTexture(*map) : QImage(), under);
            if (type == TextureType::BaseColor) baseColor = glm::vec4(1.0f);
            else if (type == TextureType::Metallic) metallic = 1.0f;
            else if (type == TextureType::Roughness) roughness = 1.0f;
            images[i] = std::make_shared<QOpenGLTexture>(image.scaled(256, 256).mirrored()); // Deprecated (FIX)
            images[i]->setWrapMode(QOpenGLTexture::Repeat);
            continue;
        }

        const bool fill = top->hasColor;
        const glm::vec3 value = fill ? top->color : glm::vec3(1.0f);
        if (type == TextureType::BaseColor) baseColor = glm::vec4(value, 1.0f);
        else if (type == TextureType::Metallic) metallic = value.r;
        else if (type == TextureType::Roughness) roughness = value.r;
        if (fill) continue;

        const QString file = QString::fromStdString(top->path);
        const QString key = file + QFileInfo(file).lastModified().toString(Qt::ISODateWithMs);
        auto& cached = previewTextures[key];
        if (!cached)
        {
            QImageReader reader(file);
            reader.setScaledSize(QSize(256, 256));
            const QImage image = reader.read();
            if (!image.isNull())
            {
                cached = std::make_shared<QOpenGLTexture>(image.mirrored());
                cached->setMinMagFilters(QOpenGLTexture::LinearMipMapLinear, QOpenGLTexture::Linear);
                cached->setWrapMode(QOpenGLTexture::Repeat);
            }
        }
        images[i] = cached;
    }

    QOpenGLFramebufferObjectFormat format;
    format.setAttachment(QOpenGLFramebufferObject::Depth);
    format.setSamples(4);
    QOpenGLFramebufferObject fbo(size, size, format);
    fbo.bind();
    glViewport(0, 0, size, size);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(0, 0, 0, 1);

    shader->Activate();
    auto location = [this](const char* name) { return glGetUniformLocation(shader->id, name); };

    for (size_t i = 0; i < TextureTypeCount; ++i)
    {
        const SubLayer* top = layer.Top(i);
        bool used = false;
        if (images[i])
        {
            images[i]->bind(units[i]);
            glUniform1i(location(samplers[i]), units[i]);
            used = true;
        }
        else if (!top && imported[i])   // unset channel: show the imported map
        {
            imported[i]->texUnit(*shader, samplers[i], units[i]);
            imported[i]->Bind();
            used = true;
        }
        glUniform1i(location(flags[i]), used ? 1 : 0);
    }

    const glm::vec3 eye(0.0f, 0.0f, 4.7f);
    const glm::mat4 camMatrix = glm::perspective(glm::radians(25.0f), 1.0f, 0.1f, 100.0f)
                                * glm::lookAt(eye, glm::vec3(0.0f), glm::vec3(0, 1, 0));
    const glm::mat4 identity(1.0f);
    glm::mat4 noShadow(0.0f);           // puts every point outside the shadow map = lit
    noShadow[3] = glm::vec4(0.0f, 0.0f, 5.0f, 1.0f);

    glUniformMatrix4fv(location("camMatrix"), 1, GL_FALSE, glm::value_ptr(camMatrix));
    glUniformMatrix4fv(location("model"), 1, GL_FALSE, glm::value_ptr(identity));
    glUniformMatrix4fv(location("lightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(noShadow));
    glUniform3fv(location("camPos"), 1, glm::value_ptr(eye));
    glUniform4f(location("materialColor"), baseColor.r, baseColor.g, baseColor.b, 1.0f);
    glUniform1f(location("metallic"), metallic);
    glUniform1f(location("roughness"), roughness);

    ibl->Bind(5, 6, 7);
    glBindVertexArray(previewVAO);
    glDrawElements(GL_TRIANGLES, previewIndexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0);

    const QImage result = fbo.toImage();
    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    if (!wasCurrent) doneCurrent();
    return result;
}

QImage GLWidget::ReadTexture(const Texture& texture)
{
    const bool wasCurrent = (QOpenGLContext::currentContext() == context());
    if (!wasCurrent) makeCurrent();

    int w = 0, h = 0;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture.id);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h);
    QImage image(w, h, QImage::Format_RGBA8888);
    if (!image.isNull())
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.bits());
    glBindTexture(GL_TEXTURE_2D, 0);

    if (!wasCurrent) doneCurrent();
    return image.mirrored();           // GL rows are bottom-up
}

void GLWidget::SetMaterialImage(Material& mat, TextureType type, const QImage& image)
{
    const char* names[] = { "diffuse", "normal", "metallic", "roughness" };
    const GLuint units[] = { 0, 3, 1, 2 };
    const int i = static_cast<int>(type);

    makeCurrent();
    mat.SetTexture(type, std::make_shared<Texture>(
                             static_cast<QOpenGLFunctions_3_3_Core*>(this), image, names[i], units[i]));
    doneCurrent();
    update();
}