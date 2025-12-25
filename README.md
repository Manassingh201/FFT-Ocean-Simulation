# Terrain Visualizer

A 3D terrain visualization application using OpenGL, GLFW, and GLM. This project renders polynomial surfaces with lighting and camera controls.

## Features

- Interactive 3D polynomial surface rendering
- Phong lighting model (ambient, diffuse, specular)
- First-person camera controls (WASD + mouse)
- Real-time surface generation with customizable functions

## Dependencies

This project uses vcpkg to manage dependencies:
- **GLEW** (OpenGL Extension Wrangler Library)
- **GLFW3** (OpenGL Framework)
- **GLM** (OpenGL Mathematics)

## Setup

### Prerequisites

- Visual Studio 2019/2022 with C++ development tools
- CMake 3.15 or later
- Git

### Installation

1. **Clone and setup vcpkg** (already done):
   ```bash
   git clone https://github.com/Microsoft/vcpkg.git
   .\vcpkg\bootstrap-vcpkg.bat
   ```

2. **Install dependencies** (already done):
   ```bash
   .\vcpkg\vcpkg.exe install glew:x64-windows
   .\vcpkg\vcpkg.exe install glfw3:x64-windows
   .\vcpkg\vcpkg.exe install glm:x64-windows
   ```

## Building

### Option 1: Using the build script
```bash
.\build.bat
```

### Option 2: Manual build
```bash
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

## Running

After building, run the executable:
```bash
.\build\Release\terrain.exe
```

## Controls

- **WASD**: Move camera
- **Mouse**: Look around
- **ESC**: Exit application

## Customization

You can modify the polynomial function in `terrain.cpp` by changing the `polynomialFunction` method in the `PolynomialSurface` class. Some examples:

```cpp
// Saddle surface (default)
return x*x - y*y + 0.5f*x*y;

// Paraboloid
return x*x + y*y;

// Sine-cosine surface
return sin(x) * cos(y);

// Monkey saddle
return x*x*x - 3*x*y*y;

// Gaussian
return exp(-(x*x + y*y));
```

## Project Structure

```
terrrain/
├── terrain.cpp          # Main source file
├── CMakeLists.txt       # CMake configuration
├── build.bat           # Build script
├── README.md           # This file
└── vcpkg/              # vcpkg installation
```

## Troubleshooting

- Make sure Visual Studio is installed with C++ development tools
- Ensure CMake is in your PATH
- If build fails, try cleaning the build directory and rebuilding 