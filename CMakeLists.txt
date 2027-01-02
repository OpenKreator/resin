cmake_minimum_required(VERSION 3.19)
project(Resin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    OpenGL
    OpenGLWidgets
    Svg
)

find_package(OpenGL REQUIRED)

qt_standard_project_setup()

set(CMAKE_AUTOUIC_SEARCH_PATHS
    ${CMAKE_CURRENT_SOURCE_DIR}/ui
)

# Qt Advanced Docking System
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(external/Qt-Advanced-Docking-System)

# Assimp (model loading)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)

# Build as a static lib so there's no assimp.dll to ship
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)

add_subdirectory(external/assimp)

# QtNodes (node editor)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

add_subdirectory(external/nodeeditor)

qt_add_executable(Resin
    WIN32 MACOSX_BUNDLE

    # Main
    src/main.cpp

    # GUI / Core
    src/core/mainwindow.cpp

    # Rendering
    src/rendering/glwidget.cpp
    src/rendering/shaderclass.cpp
    include/resin/rendering/model/vbo.h
    include/resin/rendering/model/vao.h
    include/resin/rendering/model/ebo.h
    src/rendering/model/vbo.cpp
    src/rendering/model/ebo.cpp
    src/rendering/model/vao.cpp
    src/uvview/uvviewwidget.cpp
    src/uvview/uvviewwidget.h
    include/stb/stb_image.h

    # Headers
    include/resin/core/mainwindow.h
    include/resin/rendering/glwidget.h
    include/resin/rendering/shaderclass.h

    # UI
    ui/mainwindow.ui

    #shaders + textures
    resources/shaders/default.frag
    resources/shaders/default.vert
    resources/shaders/shadow.frag
    resources/shaders/shadow.vert
    resources/shaders/light.frag
    resources/shaders/light.vert
    src/rendering/stb.cpp
    include/resin/rendering/texture.h
    src/rendering/texture.cpp
    include/resin/rendering/camera.h
    src/rendering/camera.cpp
    include/resin/rendering/model/mesh.h
    src/rendering/model/mesh.cpp

    include/resin/rendering/model/model.h
    src/rendering/model/model.cpp

    include/resin/rendering/layercompositor.h

    # Node Editor
    src/nodeeditor/nodeeditorwidget.h
    src/nodeeditor/nodeeditorwidget.cpp
    src/nodeeditor/dottedgraphicsview.h src/nodeeditor/dottedgraphicsview.cpp

    src/nodeeditor/data/NumberData.h
    src/nodeeditor/numbersourcenode.h src/nodeeditor/numbersourcenode.cpp
    src/nodeeditor/multiplynode.h src/nodeeditor/multiplynode.cpp
    src/nodeeditor/displaynode.h src/nodeeditor/displaynode.cpp
    src/nodeeditor/NodeWidgetStyle.h

    # Styling
    themes/ThemeManager.cpp
    themes/ThemeManager.h
    include/resin/rendering/material.h
    src/rendering/ibl.h src/rendering/ibl.cpp
    src/scene/scenewidget.h src/scene/scenewidget.cpp
    src/material/materialpanel.h src/material/materialpanel.cpp
    src/layers/layerspanel.h src/layers/layerspanel.cpp
    include/resin/rendering/materialpreview.h

    ${CMAKE_CURRENT_SOURCE_DIR}/resources.qrc
)

target_link_libraries(Resin
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::OpenGL
        Qt::OpenGLWidgets
        Qt::Svg
        Qt::Gui
        OpenGL::GL
        ads::qtadvanceddocking
        assimp::assimp
        QtNodes::QtNodes
)

# Icons
qt_add_resources(Resin "icon_resources"
    PREFIX "/icons"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons"
    FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/chevron-down.svg"
        resources/icons/add-layer.png
        resources/icons/delete.png
        resources/icons/add-sublayer.png
        resources/icons/add-channel.png
        resources/icons/color.png
        resources/icons/image.png
)

qt_add_resources(Resin "resin_resources"
    PREFIX "/"
    FILES
        themes/dark_theme.qss
)

target_include_directories(Resin PRIVATE
    include
    ui
)

target_compile_definitions(Resin PRIVATE
    SHADER_DIR="${CMAKE_SOURCE_DIR}/resources/shaders"
    TEXTURE_DIR="${CMAKE_SOURCE_DIR}/resources/textures"
    MODELS_DIR="${CMAKE_SOURCE_DIR}/resources/models"
)

install(TARGETS Resin
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET Resin
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
