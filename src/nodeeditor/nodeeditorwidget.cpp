#include "NodeEditorWidget.h"

#include <QVBoxLayout>
#include <QAction>
#include <QCursor>
#include <QtNodes/NodeStyle>
#include <QtNodes/ConnectionStyle>
#include <QtNodes/GraphicsViewStyle>

#include "dottedgraphicsview.h"

// Nodes
#include "NumberSourceNode.h"

NodeEditorWidget::NodeEditorWidget(QWidget *parent)
    : QWidget(parent)
{
    // Style
    QtNodes::GraphicsViewStyle::setStyle(R"({
    "GraphicsViewStyle": {
        "BackgroundColor": [26, 26, 26, 0],
        "FineGridColor": [40, 40, 40, 0],
        "CoarseGridColor": [20, 20, 20, 0]
    }
})");

    QtNodes::NodeStyle::setNodeStyle(R"({
    "NodeStyle": {
        "NormalBoundaryColor": [68, 68, 68],
        "SelectedBoundaryColor": [220, 220, 220],

        "GradientColor0": [48, 48, 48],
        "GradientColor1": [48, 48, 48],
        "GradientColor2": [48, 48, 48],
        "GradientColor3": [48, 48, 48],

        "ShadowEnabled": true,
        "ShadowColor": [20, 20, 20],
        "FontColor": [220, 220, 220],
        "FontColorFaded": [180, 180, 180],

        "ConnectionPointColor": [26, 26, 26],
        "FilledConnectionPointColor": [0, 214, 163],
        "ConnectionPointDiameter": 8.0,

        "PenWidth": 1.0,
        "HoveredPenWidth": 1.0,

        "Opacity": 1.0
    }
})");

    QtNodes::ConnectionStyle::setConnectionStyle(R"({
    "ConnectionStyle": {
        "NormalColor": [0, 214, 163],
        "LineWidth": 2.5,
        "UseDataDefinedColors": true
    }
})");

    m_registry = std::make_shared<QtNodes::NodeDelegateModelRegistry>();
    m_registry->registerModel<NumberSourceNode>("Inputs");

    m_model = new QtNodes::DataFlowGraphModel(m_registry);
    m_model->setParent(this);

    m_scene = new QtNodes::DataFlowGraphicsScene(*m_model);
    m_scene->setParent(this);

    m_view = new DottedGraphicsView(m_scene);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_view);

    // Add context menu action
    m_view->setContextMenuPolicy(Qt::ActionsContextMenu);

    auto *addNumberAction = new QAction("Add Number Source", m_view);

    connect(addNumberAction, &QAction::triggered, this, [this]()
            {
                QPointF position = m_view->mapToScene(
                    m_view->mapFromGlobal(QCursor::pos())
                    );

                auto nodeId = m_model->addNode("Number Source");

                m_model->setNodeData(
                    nodeId,
                    QtNodes::NodeRole::Position,
                    position
                    );
            });

    m_view->addAction(addNumberAction);
}
