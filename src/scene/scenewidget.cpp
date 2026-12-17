#include "scenewidget.h"
#include "resin/rendering/glwidget.h"

#include <QVBoxLayout>

SceneWidget::SceneWidget(QWidget *parent) : QWidget(parent)
{
    // Create OpenGL viewport
    m_GLWidget = new GLWidget(this);

    // Customization
    m_GLWidget->background.intensity = 0.2f;
    m_GLWidget->background.blur      = 0.9f;
    m_GLWidget->background.opacity   = 0.0f;
    m_GLWidget->background.color     = glm::vec3(0.0115f);

    // Layout
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    layout->addWidget(m_GLWidget);

    setLayout(layout);
}

void SceneWidget::LoadModel(const std::string& path)
{
    m_GLWidget->LoadModel(path);
}