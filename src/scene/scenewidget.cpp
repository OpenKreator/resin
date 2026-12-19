#include "scenewidget.h"
#include "resin/rendering/glwidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QButtonGroup>
#include <QToolButton>
#include <QLabel>
#include <QDebug>

SceneWidget::SceneWidget(QWidget *parent) : QWidget(parent)
{
    // Create OpenGL viewport
    m_GLWidget = new GLWidget(this);

    // Main layout
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Customization
    m_GLWidget->background.intensity = 0.2f;
    m_GLWidget->background.blur      = 0.9f;
    m_GLWidget->background.opacity   = 0.0f;
    m_GLWidget->background.color     = glm::vec3(0.0115f);

    layout->addWidget(m_GLWidget);

    setLayout(layout);
}

void SceneWidget::LoadModel(const std::string& path)
{
    m_GLWidget->LoadModel(path);
}