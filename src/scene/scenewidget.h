#ifndef SCENEWIDGET_H
#define SCENEWIDGET_H
#include <QWidget>

class GLWidget;

class SceneWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SceneWidget(QWidget *parent = nullptr);
    void LoadModel(const std::string& path);
    GLWidget* Viewport() const { return m_GLWidget; }

private:
    GLWidget* m_GLWidget;
};

#endif // SCENEWIDGET_H
