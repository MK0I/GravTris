# GDV21 Graphics Programming — OpenGL Student Template

This is the official starter project for the Graphics Programming class.

## Requirements

- Windows 10/11
- Visual Studio 2026 with **Desktop development with C++** installed
- x64 build tools

You do **not** need to install GLFW, GLAD, CMake, or any additional OpenGL package for this project.

## How to open the project

3. Open `GDV21_OpenGL.sln`.
4. In Visual Studio, select:
   - Configuration: `Debug`
   - Platform: `x64`
5. Select **Build > Build Solution**.
6. Press **F5** or select **Debug > Start Without Debugging**.

You should see an 800 × 600 OpenGL window with a dark background.

## Important

Keep the project folder structure unchanged. In particular, do not move or rename the `dependencies` folder.

The project uses relative paths, so it should work when the entire folder is copied to another computer.

## Project structure

```text
GDV21_OpenGL/
├── GDV21_OpenGL.sln
├── GDV21_OpenGL.vcxproj
├── glad.c
├── src/
│   └── main.cpp
└── dependencies/
    ├── include/
    │   ├── glad/
    │   ├── GLFW/
    │   └── KHR/
    └── lib/
        └── glfw3.lib
```