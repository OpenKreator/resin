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
#include "MultiplyNode.h"
#include "DisplayNode.h"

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
        "PaintedShadowEnabled": true,
        "FontColor": [220, 220, 220],
        "FontColorFaded": [180, 180, 180],

        "ConnectionPointColor": [0, 213, 162],
        "FilledConnectionPointColor": [0, 213, 162],
        "ConnectionPointDiameter": 8.0,

        "PenWidth": 1.0,
        "HoveredPenWidth": 1.0,

        "Opacity": 1.0
    }
})");

    QtNodes::ConnectionStyle::setConnectionStyle(R"({
    "ConnectionStyle": {
        "NormalColor": [0, 213, 162],
        "LineWidth": 2.5,
        "UseDataDefinedColors": false
    }
})");

    m_registry = std::make_shared<QtNodes::NodeDelegateModelRegistry>();
    m_registry->registerModel<NumberSourceNode>("Inputs");
    m_registry->registerModel<MultiplyNode>("Math");
    m_registry->registerModel<DisplayNode>("Outputs");

    m_model = new QtNodes::DataFlowGraphModel(m_registry);
    m_model->setParent(this);

    m_scene = new QtNodes::DataFlowGraphicsScene(*m_model);
    m_scene->setParent(this);

    /// Can be changed in the future for dotted background
    m_view = new DottedGraphicsView(m_scene);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_view);

    // Add context menu action
    m_view->setContextMenuPolicy(Qt::ActionsContextMenu);

    auto addNodeAction = [this](const QString &label,
                                const QString &nodeType)
    {
        auto *action = new QAction(label, m_view);

        connect(action, &QAction::triggered, this,
                [this, nodeType]()
                {
                    const int index =
                        static_cast<int>(m_model->allNodeIds().size());

                    auto nodeId = m_model->addNode(nodeType);

                    // Arrange newly created nodes in a simple grid.
                    const QPointF position(
                        100.0 + (index % 3) * 240.0,
                        100.0 + (index / 3) * 180.0
                        );

                    m_model->setNodeData(
                        nodeId,
                        QtNodes::NodeRole::Position,
                        position
                        );
                });

        m_view->addAction(action);
    };

    addNodeAction("Add Number Source", "Number Source");
    addNodeAction("Add Multiply", "Multiply");
    addNodeAction("Add Display", "Display");
}
