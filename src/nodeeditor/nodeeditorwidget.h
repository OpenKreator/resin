
#ifndef NODEEDITORWIDGET_H
#define NODEEDITORWIDGET_H

#include <QWidget>
#include <memory>

#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/NodeDelegateModelRegistry>
#include <QtNodes/DataFlowGraphicsScene>

class DottedGraphicsView;

class NodeEditorWidget : public QWidget
{
    Q_OBJECT

public:
    explicit NodeEditorWidget(QWidget *parent = nullptr);
    ~NodeEditorWidget() override = default;

private:
    std::shared_ptr<QtNodes::NodeDelegateModelRegistry> m_registry;

    QtNodes::DataFlowGraphModel *m_model = nullptr;
    QtNodes::DataFlowGraphicsScene *m_scene = nullptr;
    DottedGraphicsView *m_view = nullptr;
};

#endif // NODEEDITORWIDGET_H
