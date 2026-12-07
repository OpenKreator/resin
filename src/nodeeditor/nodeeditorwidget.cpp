
#include "NodeEditorWidget.h"
#include "SimpleGraphModel.hpp"

#include <QVBoxLayout>
#include <QAction>
#include <QCursor>
#include <QtNodes/NodeStyle>
#include <QtNodes/ConnectionStyle>
#include <QtNodes/GraphicsViewStyle>

NodeEditorWidget::NodeEditorWidget(QWidget *parent)
    : QWidget(parent)
{
    // Style
    /*
    QtNodes::GraphicsViewStyle::setStyle(R"({
    "GraphicsViewStyle": {
        "BackgroundColor": [27, 27, 27],
        "FineGridColor": [36, 39, 46],
        "CoarseGridColor": [46, 50, 59]
    }})");
    */

    // Create graph model
    m_model = new SimpleGraphModel();
    m_model->setParent(this);

    // Create graphics scene
    m_scene = new QtNodes::BasicGraphicsScene(*m_model);
    m_scene->setParent(this);

    // Create graphics view
    m_view = new QtNodes::GraphicsView(m_scene);

    // Create layout
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_view);

    // Enable right-click context menu
    m_view->setContextMenuPolicy(Qt::ActionsContextMenu);

    // Create node action
    QAction *createAction = new QAction("Create Node", m_view);

    connect(createAction, &QAction::triggered, this, [this]()
            {
                QPointF pos = m_view->mapToScene(
                    m_view->mapFromGlobal(QCursor::pos())
                    );

                auto nodeId = m_model->addNode();

                m_model->setNodeData(
                    nodeId,
                    QtNodes::NodeRole::Position,
                    pos
                    );
            });

    m_view->addAction(createAction);
}
