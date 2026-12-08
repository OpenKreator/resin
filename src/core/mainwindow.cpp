#include "../include/resin/core/mainwindow.h"
#include "../ui/ui_mainwindow.h"
#include "../include/resin/rendering/glwidget.h"

#include <QtOpenGLWidgets/QtOpenGLWidgets>
#include <iostream>
#include "DockManager.h"

#include <QFileDialog>
#include <QMenuBar>

#include <QtNodes/Version>
#include <QDebug>

#include "../src/nodeeditor/nodeeditorwidget.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Top bar / menu bar action
    QMenu* fileMenu = menuBar()->addMenu("File");
    QMenu* windowMenu = menuBar()->addMenu("Window");
    QMenu* viewsMenu = windowMenu->addMenu("Views");

    QAction* importModelAction = new QAction("Import Model...", this);
    connect(importModelAction, &QAction::triggered, this, &MainWindow::importModel);
    fileMenu->addAction(importModelAction);

    m_DockManager = new ads::CDockManager(this);

    // Node editor initaliazation
    qDebug() << "QtNodes version:" << QTNODES_VERSION_STR;
    NodeEditorWidget *nodeEditor = new NodeEditorWidget(this);
    ads::CDockWidget *NodeEditorDock = m_DockManager->createDockWidget("Node Editor");
    NodeEditorDock->setWidget(nodeEditor);

    // Create example content label - this can be any application specific
    // widget
    // Any qtwidget object can be set in a dockwidget
    gLWidget = new GLWidget(this);

    // Create a dock widget with the title Label 1 and set the created label
    // as the dock widget content
    ads::CDockWidget* DockWidget = m_DockManager->createDockWidget("Scene");
    DockWidget->setWidget(gLWidget);

    // Add the toggleViewAction of the dock widget to the menu to give
    // the user the possibility to show the dock widget if it has been closed
    // Add the dock widget to the top dock widget area
    m_DockManager->addDockWidget(ads::TopDockWidgetArea, DockWidget);
    m_DockManager->addDockWidget(ads::BottomDockWidgetArea, NodeEditorDock);

    viewsMenu->addAction(DockWidget->toggleViewAction());
    viewsMenu->addAction(NodeEditorDock->toggleViewAction());

    setWindowTitle("Resin - 3D Model Painter");

    std::cout << __cplusplus << std::endl;
}

MainWindow::~MainWindow()
{
    delete ui;
}

// Models
void MainWindow::importModel()
{
    QString path = QFileDialog::getOpenFileName(this, "Import 3D Model", "", "3D Models (*.obj *.fbx *.gltf *.glb *.dae)");

    if(path.isEmpty())
        return;

    gLWidget->LoadModel(path.toStdString());
}