#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "DockManager.h"
#include "../src/scene/scenewidget.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void importModel();

private:
    Ui::MainWindow *ui;
    ads::CDockManager* m_DockManager;

    SceneWidget* m_SceneWidget;

protected:
    void showEvent(QShowEvent* event) override;
};

#endif // MAINWINDOW_H
