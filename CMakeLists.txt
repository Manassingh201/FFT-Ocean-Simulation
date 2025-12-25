cmake_minimum_required(VERSION 3.15)
project(TerrainVisualizer)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(glad CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(FFTW3f CONFIG QUIET)

# Create executable
add_executable(terrain 
    main.cpp
    Application.cpp
    Camera.cpp
    Ocean.cpp
    Vector.cpp
    fft.cpp
)

# Link libraries
target_link_libraries(terrain PRIVATE 
    glad::glad
    glfw
    glm::glm
    OpenGL::GL
)

# Link FFTW3f if available via vcpkg; otherwise rely on system linking flags
if (FFTW3f_FOUND)
    target_link_libraries(terrain PRIVATE FFTW3::fftw3f)
    target_compile_definitions(terrain PRIVATE HAVE_FFTW3F=1)
endif()

# Set compiler flags for Windows
if(WIN32)
    target_compile_definitions(terrain PRIVATE NOMINMAX _USE_MATH_DEFINES)
endif() 