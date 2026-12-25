#include "scenewidget.h"
#include "resin/rendering/glwidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QButtonGroup>
#include <QToolButton>
#include <QLabel>
#include <QDebug>
#include <QComboBox>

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
    m_GLWidget->background.blur      = 1.0f;
    m_GLWidget->background.opacity   = 0.05f;
    m_GLWidget->background.color     = glm::vec3(0.0115f);

    layout->addWidget(m_GLWidget);

    auto* modeBox = new QComboBox(m_GLWidget);
    // Order must match the ViewMode enum
    modeBox->addItems({ "Material", "UV Checker", "Normal", "Albedo", "Roughness" });
    modeBox->setFocusPolicy(Qt::NoFocus);   // keep keyboard focus off the dropdown
    modeBox->setCursor(Qt::PointingHandCursor);
    modeBox->setFixedWidth(160);
    modeBox->setStyleSheet(R"(
    QComboBox {
        background-color: #1e1e1e;
        color: #dddddd;

        border: 1px solid #333333;
        border-radius: 8px;

        padding: 5px 8px;
        padding-right: 28px;

        min-height: 20px;
        font-size: 12px;
    }

    QComboBox:hover {
        border-color: #555555;
        background-color: #242424;
    }

    QComboBox:focus {
        border-color: #666666;
    }

    /* Dropdown button */
    QComboBox::drop-down {
        subcontrol-origin: padding;
        subcontrol-position: top right;

        width: 24px;

        border: none;
        border-left: 0px solid #00000000;

        background-color: transparent;
    }

    /* Arrow */
    QComboBox::down-arrow {
        width: 12px;
        height: 12px;

        image: url(:/icons/chevron-down.svg);
    }

    /* Popup */
    QComboBox QAbstractItemView {
        background-color: #222222;
        color: #dddddd;

        border: 1px solid #383838;
        outline: none;

        selection-background-color: #383838;
        selection-color: #ffffff;

        padding: 3px;
    }

    QComboBox QAbstractItemView::item {
        min-height: 24px;
        padding: 4px 8px;
        border-radius: 2px;
    }

    QComboBox QAbstractItemView::item:hover {
        background-color: #303030;
    }

    QComboBox QAbstractItemView::item:selected {
        background-color: #383838;
    }
)");

    auto* overlay = new QHBoxLayout(m_GLWidget);
    overlay->setContentsMargins(0, 10, 10, 0);
    overlay->addWidget(modeBox, 0, Qt::AlignTop | Qt::AlignRight);

    connect(modeBox, &QComboBox::currentIndexChanged, this, [this](int index) {
        m_GLWidget->viewMode = static_cast<ViewMode>(index);
        m_GLWidget->update();
    });

    setLayout(layout);
}

void SceneWidget::LoadModel(const std::string& path)
{
    m_GLWidget->LoadModel(path);
}