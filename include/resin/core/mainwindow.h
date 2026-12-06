#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "DockManager.h"
#include "../include/resin/rendering/glwidget.h"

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

    GLWidget* gLWidget;
};
#endif // MAINWINDOW_H
