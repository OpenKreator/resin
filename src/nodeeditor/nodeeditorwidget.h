#ifndef NODEEDITORWIDGET_H
#define NODEEDITORWIDGET_H

#include <QWidget>

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/GraphicsView>

class SimpleGraphModel;

class NodeEditorWidget : public QWidget
{
    Q_OBJECT

public:
    explicit NodeEditorWidget(QWidget *parent = nullptr);
    ~NodeEditorWidget() override = default;

private:
    SimpleGraphModel *m_model = nullptr;
    QtNodes::BasicGraphicsScene *m_scene = nullptr;
    QtNodes::GraphicsView *m_view = nullptr;
};

#endif // NODEEDITORWIDGET_H
