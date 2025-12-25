@echo off
setlocal ENABLEDELAYEDEXPANSION
echo Building Terrain Visualizer with vcpkg...

REM Determine vcpkg root
set VCPKG_ROOT=%~dp0vcpkg

REM Bootstrap vcpkg if needed
if not exist "%VCPKG_ROOT%\vcpkg.exe" (
    echo Bootstrapping vcpkg...
    call "%VCPKG_ROOT%\bootstrap-vcpkg.bat"
    if %ERRORLEVEL% NEQ 0 (
        echo vcpkg bootstrap failed!
        exit /b 1
    )
)

REM Install required dependencies (no-manifest mode)
set VCPKG_TRIPLET=x64-windows
echo Installing dependencies with vcpkg for triplet %VCPKG_TRIPLET%...
"%VCPKG_ROOT%\vcpkg.exe" install glad:%VCPKG_TRIPLET% glfw3:%VCPKG_TRIPLET% glm:%VCPKG_TRIPLET% fftw3:%VCPKG_TRIPLET%
if %ERRORLEVEL% NEQ 0 (
    echo vcpkg install failed!
    exit /b 1
)

if not exist "build" mkdir build
cd build

cmake .. ^
  -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake" ^
  -DVCPKG_TARGET_TRIPLET=%VCPKG_TRIPLET% ^
  -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% NEQ 0 (
    echo CMake configuration failed!
    exit /b 1
)

cmake --build . --config Release
if %ERRORLEVEL% NEQ 0 (
    echo Build failed!
    exit /b 1
)

echo Build completed successfully!
echo Executable is located at: build\Release\terrain.exe
endlocal