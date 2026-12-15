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

    model.reset();
    floor.reset();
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
    makeCurrent();

    try
    {
        auto newModel = std::make_unique<Model>(
            static_cast<QOpenGLFunctions_3_3_Core*>(this),
            path.c_str(),
            material
            );

        model = std::move(newModel);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Failed to load model: "
                  << e.what() << std::endl;
    }

    doneCurrent();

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

    // Vertices coordinates
    Vertex vertices[] =
        {
            // Position, Normal, Color, UV, Tangent, Bitangent

            Vertex{
                glm::vec3(-1.0f, 0.0f,  1.0f),
                glm::vec3(0.0f, 1.0f, 0.0f),
                glm::vec3(1.0f),
                glm::vec2(0.0f, 0.0f),
                glm::vec3(1.0f, 0.0f, 0.0f),
                glm::vec3(0.0f, 0.0f, -1.0f)
            },

            Vertex{
                glm::vec3(-1.0f, 0.0f, -1.0f),
                glm::vec3(0.0f, 1.0f, 0.0f),
                glm::vec3(1.0f),
                glm::vec2(0.0f, 1.0f),
                glm::vec3(1.0f, 0.0f, 0.0f),
                glm::vec3(0.0f, 0.0f, -1.0f)
            },

            Vertex{
                glm::vec3(1.0f, 0.0f, -1.0f),
                glm::vec3(0.0f, 1.0f, 0.0f),
                glm::vec3(1.0f),
                glm::vec2(1.0f, 1.0f),
                glm::vec3(1.0f, 0.0f, 0.0f),
                glm::vec3(0.0f, 0.0f, -1.0f)
            },

            Vertex{
                glm::vec3(1.0f, 0.0f, 1.0f),
                glm::vec3(0.0f, 1.0f, 0.0f),
                glm::vec3(1.0f),
                glm::vec2(1.0f, 0.0f),
                glm::vec3(1.0f, 0.0f, 0.0f),
                glm::vec3(0.0f, 0.0f, -1.0f)
            }
        };

    // Indices for vertices order
    GLuint indices[] =
        {
            0, 1, 2,
            0, 2, 3
        };


    std::string parentDir = std::string(TEXTURE_DIR) + "/";
    auto floorTexture = std::make_shared<Texture>(gl, (parentDir + "planks.png").c_str(), "diffuse", 0,  GL_RGBA, GL_UNSIGNED_BYTE);

    // Textures
    auto floorMaterial = std::make_shared<Material>();
    floorMaterial->name = "Floor";
    floorMaterial->baseColor = glm::vec4(1.0f);
    floorMaterial->metallic = 0.0f;
    floorMaterial->roughness = 1.0f;
    floorMaterial->SetTexture(TextureType::BaseColor, floorTexture);

    auto testMaterial = std::make_shared<Material>();
    testMaterial->name = "PBR Test Material";
    testMaterial->baseColor = glm::vec4(1.0f);
    testMaterial->metallic = 0.0f;
    testMaterial->roughness = 0.8f;
    auto baseTexture = std::make_shared<Texture>(gl, (parentDir + "PavingStones021_4K-PNG_Color.png").c_str(), "basecolor", 0, GL_RGBA, GL_UNSIGNED_BYTE);
    //auto metallicTexture = std::make_shared<Texture>(gl, (parentDir + "metallic.png").c_str(), "metallic", 1, GL_RED, GL_UNSIGNED_BYTE);
    auto roughnessTexture = std::make_shared<Texture>(gl, (parentDir + "PavingStones021_4K-PNG_Roughness.png").c_str(), "roughness", 2, GL_RED, GL_UNSIGNED_BYTE);
    auto normalTexture  = std::make_shared<Texture>(gl, (parentDir + "PavingStones021_4K-PNG_NormalGL.png").c_str(), "normal", 3, GL_RGB, GL_UNSIGNED_BYTE);
    testMaterial->SetTexture(TextureType::BaseColor, baseTexture);
    //testMaterial->SetTexture(TextureType::Metallic, metallicTexture);
    testMaterial->SetTexture(TextureType::Roughness, roughnessTexture);
    testMaterial->SetTexture(TextureType::Normal, normalTexture);

    // Mesh
    shader = new Shader(gl, "default.vert", "default.frag");
    std::vector <Vertex> verts(vertices, vertices + sizeof(vertices) / sizeof(Vertex));
    std::vector <GLuint> ind(indices, indices + sizeof(indices) / sizeof(GLuint));
    floor = std::make_unique<Mesh>(gl, verts, ind, testMaterial);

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

    LoadModel(std::string(MODELS_DIR) + "/sphere.obj", testMaterial);
}

void GLWidget::paintGL()
{
    // Called every frame (?)
    // Set every pixel in the fram buffer to the current clear color
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    //camera->Inputs(keys);
    camera->UpdateMatrix(25.0f, 0.1f, 100.0f);

    //floor->Draw(*shader, *camera);
    light->Draw(*lightShader, *camera);

    if (model)
    {
        model->Draw(*shader, *camera);
    }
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
