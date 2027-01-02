#ifndef GLWIDGET_H
#define GLWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QObject>
#include <QTimer>
#include <QSet>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QCursor>
#include <QWheelEvent>
#include <functional>

#include <QDateTime>
#include <QFileInfo>
#include <QOpenGLFramebufferObject>
#include <QOpenGLTexture>

#include <memory>

#include "../include/resin/rendering/shaderclass.h"
#include "../include/resin/rendering/texture.h"
#include "../include/resin/rendering/camera.h"
#include "../Include/resin/rendering/layercompositor.h"
#include "../include/resin/rendering/model/mesh.h"
#include "../Include/resin/rendering/model/model.h"
#include "../src/rendering/ibl.h"

enum class ViewMode { Lit = 0, UVChecker, Normal, Albedo, Roughness };

class GLWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT
public:
    GLWidget(QWidget* parent = nullptr);
    ~GLWidget();

    // Model voids
    void LoadModel(const std::string& path, std::shared_ptr<Material> material = nullptr);
    Background background;

    std::function<void()> onModelsChanged;
    ViewMode viewMode = ViewMode::Lit;
    const std::vector<std::unique_ptr<Model>>& Models() const { return models; }
    std::vector<std::shared_ptr<Material>> Materials() const;
    bool SetMaterialTexture(Material& mat, TextureType type, const std::string& path); // "" clears
    QImage RenderPreview(const MaterialLayer& layer, const Material& mat, int size = 128);

    QImage ReadTexture(const Texture& texture);
    void SetMaterialImage(Material& mat, TextureType type, const QImage& image);

protected:
    void initializeGL();
    void paintGL();
    void resizeGL(int w, int h);

    // Event voids
    void keyPressEvent(QKeyEvent* event);
    void keyReleaseEvent(QKeyEvent* event);
    void mousePressEvent(QMouseEvent* event);
    void mouseReleaseEvent(QMouseEvent* event);
    void mouseMoveEvent(QMouseEvent* event);
    void wheelEvent(QWheelEvent* event);

private:
    Shader* shader = nullptr;
    Shader* lightShader = nullptr;

    Texture* planks = nullptr;
    Texture* planksSpec = nullptr;

    std::vector<std::unique_ptr<Model>> models;

    Shader* debugShader = nullptr;

    GLuint shadowSampler = 0;
    float lightAngleDeg = 8.0f;   // apparent light size: 0.5 = real sun, 4-10 = soft sky look

    unsigned int texture;

    QTimer* timer;
    float rotation = 0.0f;

    Camera* camera = nullptr;

    QSet<int> keys;

    bool mouseLook = false;
    QPoint lastMousePos;
    void CenterCursor();
    bool ignoreNextMouseMove = false;
    bool ignoreWarpEvent = false;

    // Depth / shadow
    GLuint shadowFBO = 0, shadowTex = 0;
    int shadowSize = 2048;
    Shader* depthShader = nullptr;
    glm::vec3 lightDir = glm::normalize(glm::vec3(1.0f, 1.0f, 0.0f)); // surface -> light
    glm::mat4 lightSpace = glm::mat4(1.0f);
    float shadowRadius = 3.0f; // half-extent of the ortho box, in world units

    std::unique_ptr<IBL> ibl;

    void BuildPreviewSphere();
    GLuint previewVAO = 0, previewVBO = 0, previewEBO = 0;
    GLsizei previewIndexCount = 0;
    QHash<QString, std::shared_ptr<QOpenGLTexture>> previewTextures;
    QHash<QString, std::shared_ptr<Texture>> textureCache;
};

#endif // GLWIDGET_H
