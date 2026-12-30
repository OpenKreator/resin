#include <QtGlobal>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#endif

#include "../include/resin/core/mainwindow.h"
#include "../ui/ui_mainwindow.h"
#include "../themes/ThemeManager.h"

#include "../src/scene/scenewidget.h"
#include "../src/uvview/uvviewwidget.h"
#include "../src/material/materialpanel.h"
#include "../src/layers/layerspanel.h"

#include "resin/rendering/glwidget.h"

#include <QtOpenGLWidgets/QtOpenGLWidgets>
#include <iostream>
#include "DockManager.h"

#include <QFileDialog>
#include <QMenuBar>
#include <QSplitter>
#include <QtNodes/Version>
#include <QDebug>

void MainWindow::showEvent(QShowEvent* event)
{
    QMainWindow::showEvent(event);

#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(winId());

    COLORREF caption = RGB(0x22, 0x22, 0x22);
    DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &caption, sizeof(caption));

    COLORREF text = RGB(0xFF, 0xFF, 0xFF);
    DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR, &text, sizeof(text));
#endif
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ThemeManager::ApplyDarkTheme();

    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor("#222222"));
    setPalette(pal);

    // Top bar / menu bar action
    QMenu* fileMenu = menuBar()->addMenu("File");
    QMenu* editMenu = menuBar()->addMenu("Edit");
    QMenu* toolsMenu = menuBar()->addMenu("Tools");
    QMenu* viewsMenu = menuBar()->addMenu("Views");
    QMenu* helpMenu = menuBar()->addMenu("Help");

    QAction* importModelAction = new QAction("Import Model...", this);
    connect(importModelAction, &QAction::triggered, this, &MainWindow::importModel);
    fileMenu->addAction(importModelAction);

    // Configure ADS before creating the dock manager
    ads::CDockManager::setConfigFlag(ads::CDockManager::OpaqueSplitterResize, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::FocusHighlighting, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::EqualSplitOnInsertion, false);
    m_DockManager = new ads::CDockManager(this);
    m_DockManager->setStyleSheet(m_DockManager->styleSheet() + qApp->styleSheet());

    // Create example content label - this can be any application specific
    // Any qtwidget object can be set in a dockwidget
    // Create a dock widget with the title Label 1 and set the created label
    // as the dock widget content
    m_SceneWidget = new SceneWidget(this);

    ads::CDockWidget* SceneDock =
        m_DockManager->createDockWidget("Scene");

    SceneDock->setWidget(m_SceneWidget);

    // this must be the first dock added
    ads::CDockAreaWidget* CentralArea = m_DockManager->setCentralWidget(SceneDock);

    auto* uvView = new UVViewWidget(this);
    ads::CDockWidget* uvDock = m_DockManager->createDockWidget("UV View");
    uvDock->setWidget(uvView);
    m_DockManager->addDockWidget(ads::RightDockWidgetArea, uvDock, CentralArea);
    viewsMenu->addAction(uvDock->toggleViewAction());

    GLWidget* viewport = m_SceneWidget->Viewport();

    auto* materialPanel = new MaterialPanel(viewport, this);
    ads::CDockWidget* materialDock = m_DockManager->createDockWidget("Material");
    materialDock->setWidget(materialPanel);
    m_DockManager->addDockWidget(ads::LeftDockWidgetArea, materialDock, CentralArea);
    viewsMenu->addAction(materialDock->toggleViewAction());

    auto* layersPanel = new LayersPanel(viewport, this);

    materialPanel->onMaterialChanged = [materialPanel, layersPanel] {
        layersPanel->SetMaterial(materialPanel->Current());
    };
    layersPanel->onLayersChanged = [materialPanel] { materialPanel->Refresh(); };

    ads::CDockWidget* layersDock = m_DockManager->createDockWidget("Layers");
    layersDock->setWidget(layersPanel);
    m_DockManager->addDockWidget(ads::BottomDockWidgetArea, layersDock, uvDock->dockAreaWidget());
    viewsMenu->addAction(layersDock->toggleViewAction());

    viewport->onModelsChanged = [uvView, materialPanel, viewport] {
        uvView->SetModels(viewport->Models());
        materialPanel->SetMaterials(viewport->Materials());
    };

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

    //viewsMenu->addAction(AssetsDock->toggleViewAction());
    //viewsMenu->addAction(PropertiesDock->toggleViewAction());
    //viewsMenu->addAction(NodeEditorDock->toggleViewAction());

    // Resize elements
    m_SceneWidget->setMinimumSize(400, 300);
    resize(1600, 1000);

    //assetsWidget->setMinimumWidth(180);
    //propertiesWidget->setMinimumWidth(220);
    //nodeEditor->setMinimumHeight(100);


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

    m_SceneWidget->LoadModel(path.toStdString());
}