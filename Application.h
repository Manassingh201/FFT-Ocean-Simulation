#ifndef APPLICATION_H
#define APPLICATION_H

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Camera.h"
#include "Ocean.h"
#include "Vector.h"

class Application {
private:
    GLFWwindow* window;
    Camera camera;
    Ocean ocean;
    
    // Window dimensions
    int width;
    int height;
    
    // Input handling
    float lastX;
    float lastY;
    bool firstMouse;
    float deltaTime;
    float lastFrame;
    bool fKeyPressed;
    
    // Performance monitoring
    float frameCount;
    float timeAccumulator;
    float lastPerfTime;

public:
    Application(int width = 1200, int height = 800);
    ~Application();
    
    bool initialize();
    void run();
    
private:
    void processInput();
    static void mouseCallback(GLFWwindow* window, double xpos, double ypos);
};

#endif // APPLICATION_H

