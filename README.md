
# Resin

**Description**:  Resin is an open-source 3D texturing and painting application designed to eventually help creators achieve similar results to those produced by professional software like Adobe Substance 3D Painter.

**Status**:  Early development (Pre-alpha). Development is currently just focused on the applications foundation and making the graphical interface and rendering system.

## Installation

### Prerequisites

- [Qt Online Installer](https://doc.qt.io/qt-6/qt-online-installation.html) - Qt 6.5 or newer, including the required modules and a compatible MSVC kit.
- [CMake](https://cmake.org/download/) - Version 3.19 or newer.
- [Visual Studio Build Tools](https://visualstudio.microsoft.com/downloads/) - MSVC C++ build tools and Windows SDK.
- [Git](https://git-scm.com/) - Required to clone the repository.
- [Ninja](https://github.com/ninja-build/ninja/releases) - Required if using the Ninja build system.

**C++ standard:** C++17

### Required Qt Modules

The following Qt 6 modules are required:

- Qt Core
- Qt Gui
- Qt Widgets
- Qt OpenGL
- Qt OpenGLWidgets
- Qt Svg

### Third-Party Dependencies

- **[Qt Advanced Docking System](https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System)** - Provides the application's dockable window interface.
- **[Assimp](https://github.com/assimp/assimp)** - Used for importing 3D models. The current build enables OBJ, FBX, and glTF importers.
- **[QtNodes](https://github.com/paceholder/nodeeditor)** - Provides the foundation for the node-based editor.
- **OpenGL** - Used for hardware-accelerated rendering.

### Building with Qt Creator

1. Clone the Resin repository:

   ```sh
   git clone --recurse-submodules https://github.com/OpenKreator/resin.git
   ```

2. Open **Qt Creator**.

3. Select **File → Open File or Project**.

4. Navigate to the cloned repository and select `CMakeLists.txt`.

5. Select a configured Qt kit with a compatible MSVC compiler.

6. Allow CMake to configure the project and resolve its dependencies.

7. Once configuration is complete, build and run Resin using the **Run** button.

### Building with CMake

The following instructions use the Ninja build system and assume you're using the **x64 Native Tools Command Prompt for Visual Studio 2022**.

1. Clone the Resin repository:

   ```sh
   git clone --recurse-submodules https://github.com/OpenKreator/resin.git
   cd resin
   ```

2. Configure the project using Ninja:

   ```sh
   cmake -S . -B build -G Ninja
   ```

   If CMake cannot automatically locate your Qt installation, specify its installation directory:

   ```sh
   cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:/Qt/6.12.0/msvc2022_64"
   ```

   Adjust the path to match your installed Qt version and compiler kit.

3. Build the application:

   ```sh
   cmake --build build
   ```

4. The generated executable will be located in the build directory.

### Deployment

The deployment script is executed as part of the CMake installation process:

```sh
cmake --install build
```

## Usage

Usage instructions and application documentation will be added as development progresses and the application becomes more functional.

## Getting Help

If you have questions, concerns, or encounter bugs while building or running Resin, please open an issue in the [GitHub Issue Tracker](https://github.com/OpenKreator/resin/issues).

When submitting an issue, please include:

- A description of the issue.
- Steps to reproduce the problem.
- Any relevant error messages or build output.
- Your operating system and development environment.

Please provide as much detail as possible to help identify and resolve the issue.

## Getting Involved

Resin is an open-source project in its early stages of development. Contributions, feedback, and suggestions are welcome.

If you're interested in contributing, feel free to open an issue to discuss ideas, report problems, or suggest improvements.

## Open Source Licensing Info

Resin is licensed under the **GNU General Public License v3.0 (GPL-3.0-only)**.

You are free to use, study, modify, and redistribute Resin, including for commercial purposes, under the terms of the GPL-3.0 license.

See the [LICENSE](LICENSE.md) file for the full license text.

Third-party libraries included in the project retain their respective licenses.
