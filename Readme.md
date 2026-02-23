# Nexus Logistics: Multi-Threaded Inventory & Trading System

A high-performance console application simulating real-world logistics operations. Handles thousands of simultaneous transactions across multiple warehouses while maintaining data integrity through advanced multi-threading and synchronization mechanisms.

## Features

- **Multi-Warehouse Management**: Coordinate inventory across distributed warehouse locations
- **Real-Time Transaction Processing**: Handle concurrent buy/sell operations without data corruption
- **Thread-Safe Operations**: Implements mutex for data consistency
- **Performance Monitoring**: Track system metrics (possibly)??

## Project Structure

```
Comp315-Project/
├── src/ (source for the application)
│   ├── Main.cpp
│   └── Menu.cpp
│   
├── lib/ (class implementations)
│   ├── Product.cpp
│   ├── Food.cpp
│   ├── InventoryManager.cpp
│   ├── Order.cpp
│   ├── Warehouse.cpp
│   ├── WarehouseNetwork.cpp
│   ├── Data.cpp  (loads sample products)
│   └── Electronics.cpp
├── include/ (class definitions)
│   ├── Product.h
│   ├── InventoryManager.h
│   ├── WarehouseNetwork.h
````markdown
# Nexus Logistics: Multi-Threaded Inventory & Trading System

A high-performance console application simulating real-world logistics operations. Handles thousands of simultaneous transactions across multiple warehouses while maintaining data integrity through advanced multi-threading and synchronization mechanisms.

## Features

- **Multi-Warehouse Management**: Coordinate inventory across distributed warehouse locations
- **Real-Time Transaction Processing**: Handle concurrent buy/sell operations without data corruption
- **Thread-Safe Operations**: Implements mutex for data consistency
- **Performance Monitoring**: Track system metrics (possibly)??

## Project Structure

```
Comp315-Project/
├── src/ (source for the application)
│   ├── Main.cpp
│   └── Menu.cpp
│   
├── lib/ (class implementations)
│   ├── Product.cpp
│   ├── Food.cpp
│   ├── InventoryManager.cpp
│   ├── Order.cpp
│   ├── Warehouse.cpp
│   ├── WarehouseNetwork.cpp
│   ├── Data.cpp  (loads sample products)
│   └── Electronics.cpp
├── include/ (class definitions)
│   ├── Product.h
│   ├── InventoryManager.h
│   ├── WarehouseNetwork.h
│   ├── Order.h
│   ├── Data.h
│   ├── Food.h
│   ├── Warehouse.h
│   └── Electronics.h
├── tests/ (unit tests)
│   ├── Inventory_test.cpp
│   └── Product_test.cpp
├── Readme.md
└── .gitignore
```

## Dear ImGui integration (Windows)

This section explains how to download and integrate Dear ImGui (C++ library) into projects using Code::Blocks and VS Code on Windows. Instructions target a MinGW/MSYS2 toolchain (recommended) and also note MSVC options.

**Prerequisites**
- Git: https://git-scm.com/
- MSYS2 (recommended for up-to-date MinGW toolchain): https://www.msys2.org/
- Code::Blocks (with MinGW) or VS Code
- GLFW and an OpenGL loader (GLAD/GL3W) or an existing backend (SDL2, DirectX)

Overview: clone/download Dear ImGui, add required `.cpp` and header files to your project, add backend files (for example `imgui_impl_glfw.cpp` and `imgui_impl_opengl3.cpp`), add include directories, and link the required libraries.

1) Download Dear ImGui

- Clone the repo:

```powershell
git clone https://github.com/ocornut/imgui.git
```

- Or download the ZIP and extract it. Keep the `imgui` folder accessible from your project.

2) Files to add to your project

- Core sources (required): `imgui.cpp`, `imgui.h`, `imgui_draw.cpp`, `imgui_widgets.cpp`, `imgui_tables.cpp`.
- Backend sources (choose the backend you want): `backends/imgui_impl_glfw.cpp`, `backends/imgui_impl_opengl3.cpp` (or one of the other backends in `backends/`).
- Examples are in `examples/` — copy a working example and adapt it.

3) Recommended toolchain on Windows (MSYS2 + MinGW)

- Install MSYS2 from https://www.msys2.org/ and open the MSYS2 MinGW 64-bit shell. Update and install development packages:

```bash
pacman -Syu
pacman -S --needed base-devel mingw-w64-x86_64-toolchain mingw-w64-x86_64-cmake mingw-w64-x86_64-glfw
```

Install a GL loader such as `glad` if using OpenGL backend.

4) Code::Blocks integration (MinGW)

- Create a project (Console or Empty).
- Copy the `imgui` folder into your project (eg. `third_party/imgui`) or reference it externally.
- Add these `.cpp` files to the project: `imgui.cpp`, `imgui_draw.cpp`, `imgui_widgets.cpp`, `imgui_tables.cpp`, and your chosen backend `imgui_impl_*.cpp` plus `main.cpp`.
- Add include search directories: Project -> Build options -> Search directories -> Compiler -> add the `imgui` and `imgui/backends` paths.
- Linker: add the required libraries, e.g. `-lglfw -lopengl32 -lgdi32` (or `libglfw3.a` if using static lib). If you installed GLFW via MSYS2, these libs are on the MinGW path.

5) VS Code integration (MinGW/MSYS2)

- Put `imgui` in your workspace or reference it.
- Add include paths to `.vscode/c_cpp_properties.json` for IntelliSense.
- Create a `tasks.json` build task or use CMake. Example g++ command (run in MSYS2 MinGW64 shell):

```bash
g++ -std=c++17 -Iimgui -Iimgui/backends -I<glad-includes> \
	main.cpp imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_widgets.cpp imgui/imgui_tables.cpp \
	imgui/backends/imgui_impl_glfw.cpp imgui/backends/imgui_impl_opengl3.cpp \
	-L<path-to-glfw-lib> -lglfw -lopengl32 -lgdi32 -o my_app.exe
```

- Example `tasks.json` (minimal):

```json
{
	"version": "2.0.0",
	"tasks": [
		{
			"label": "build imgui app",
			"type": "shell",
			"command": "g++",
			"args": [
				"-std=c++17",
				"-Iimgui",
				"-Iimgui/backends",
				"main.cpp",
				"imgui/imgui.cpp",
				"imgui/imgui_draw.cpp",
				"imgui/imgui_widgets.cpp",
				"imgui/imgui_tables.cpp",
				"imgui/backends/imgui_impl_glfw.cpp",
				"imgui/backends/imgui_impl_opengl3.cpp",
				"-lglfw",
				"-lopengl32",
				"-lgdi32",
				"-o",
				"my_app.exe"
			]
		}
	]
}
```

6) Example `main.cpp`

- Use one of the examples from `examples/` (for example `example_glfw_opengl3`) as your `main.cpp` starting point. That ensures correct setup of the backends.

7) Troubleshooting

- Undefined references: make sure backend `.cpp` files are compiled and libraries are linked.
- Include errors: verify include paths in project settings or `.vscode/c_cpp_properties.json`.
- Prefer MSYS2 over older MinGW distributions for fewer compatibility issues.

8) Links

- Dear ImGui: https://github.com/ocornut/imgui
- MSYS2: https://www.msys2.org/
- GLFW: https://www.glfw.org/

If you want, I can add a working `main.cpp` sample and `.vscode` config to this repo.
