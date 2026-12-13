#include "../include/resin/core/mainwindow.h"
#include "../ui/ui_mainwindow.h"
#include "../include/resin/rendering/glwidget.h"
#include "../themes/ThemeManager.h"

#include <QtOpenGLWidgets/QtOpenGLWidgets>
#include <iostream>
#include "DockManager.h"

#include <QFileDialog>
#include <QMenuBar>
#include <QSplitter>
#include <QtNodes/Version>
#include <QDebug>

#include "../src/nodeeditor/nodeeditorwidget.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ThemeManager::ApplyDarkTheme();

    // Top bar / menu bar action
    QMenu* fileMenu = menuBar()->addMenu("File");
    QMenu* windowMenu = menuBar()->addMenu("Window");
    QMenu* viewsMenu = windowMenu->addMenu("Views");

    QAction* importModelAction = new QAction("Import Model...", this);
    connect(importModelAction, &QAction::triggered, this, &MainWindow::importModel);
    fileMenu->addAction(importModelAction);

    // Configure ADS before creating the dock manager
    ads::CDockManager::setConfigFlag(ads::CDockManager::OpaqueSplitterResize, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::FocusHighlighting, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::EqualSplitOnInsertion, false);
    // setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_DockManager = new ads::CDockManager(this);

    // Create example content label - this can be any application specific
    // Any qtwidget object can be set in a dockwidget
    // Create a dock widget with the title Label 1 and set the created label
    // as the dock widget content
    gLWidget = new GLWidget(this);

    ads::CDockWidget* SceneDock =
        m_DockManager->createDockWidget("Scene");

    SceneDock->setWidget(gLWidget);

    // this must be the first dock added
    ads::CDockAreaWidget* CentralArea = m_DockManager->setCentralWidget(SceneDock);

    // Example Asset browser
    /*
    QWidget* assetsWidget = new QWidget();
    ads::CDockWidget* AssetsDock = m_DockManager->createDockWidget("Assets");
    AssetsDock->setWidget(assetsWidget);
    m_DockManager->addDockWidget(ads::LeftDockWidgetArea, AssetsDock, CentralArea);

    // Example Properties browser
    QWidget* propertiesWidget = new QWidget();
    ads::CDockWidget* PropertiesDock = m_DockManager->createDockWidget("Properties");
    PropertiesDock->setWidget(propertiesWidget);
    m_DockManager->addDockWidget(ads::RightDockWidgetArea, PropertiesDock, CentralArea);

    // Node editor initaliazation
    qDebug() << "QtNodes version:" << QTNODES_VERSION_STR;
    NodeEditorWidget* nodeEditor = new NodeEditorWidget(this);
    ads::CDockWidget* NodeEditorDock = m_DockManager->createDockWidget("Node Editor");
    NodeEditorDock->setWidget(nodeEditor);
    m_DockManager->addDockWidget(ads::BottomDockWidgetArea, NodeEditorDock, CentralArea);
    */

    viewsMenu->addAction(SceneDock->toggleViewAction());
    /*
    viewsMenu->addAction(AssetsDock->toggleViewAction());
    viewsMenu->addAction(PropertiesDock->toggleViewAction());
    viewsMenu->addAction(NodeEditorDock->toggleViewAction());
    */

    // Resize elements
    gLWidget->setMinimumSize(400, 300);
    resize(1600, 1000);
    /*
    assetsWidget->setMinimumWidth(180);
    propertiesWidget->setMinimumWidth(220);
    nodeEditor->setMinimumHeight(100);
    */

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