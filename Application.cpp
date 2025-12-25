#include "Application.h"
#include <iostream>
#include <cmath>

Application::Application(int width, int height) 
    : window(nullptr), 
      camera(glm::vec3(0.0f, 40.0f, 100.0f)),
      ocean(128, 0.0005f, Vector2(16.0f, 16.0f), 64.0f, true),
      width(width), height(height),
      lastX(width / 2.0f), lastY(height / 2.0f),
      firstMouse(true), deltaTime(0.0f), lastFrame(0.0f),
      fKeyPressed(false), frameCount(0), timeAccumulator(0), lastPerfTime(0) {
    std::cout << "Application constructor completed" << std::endl;
    std::cout.flush();
}

Application::~Application() {
    if (window) {
        glfwDestroyWindow(window);
    }
    glfwTerminate();
}

bool Application::initialize() {
    std::cout << "Initializing GLFW..." << std::endl;
    std::cout.flush();
    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        std::cerr.flush();
        return false;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    // Create window
    std::cout << "Creating GLFW window..." << std::endl;
    std::cout.flush();
    window = glfwCreateWindow(width, height, "Ocean Wave Simulation with FFT", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        std::cerr.flush();
        glfwTerminate();
        return false;
    }
    std::cout << "GLFW window created successfully" << std::endl;
    std::cout.flush();
    
    glfwMakeContextCurrent(window);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    
    // Store window pointer for callbacks
    glfwSetWindowUserPointer(window, this);
    
    // Initialize GLAD
    std::cout << "Initializing GLAD..." << std::endl;
    std::cout.flush();
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        std::cerr.flush();
        return false;
    }
    std::cout << "GLAD initialized successfully" << std::endl;
    std::cout.flush();
    
    // Initialize Ocean's OpenGL resources
    std::cout << "Initializing Ocean OpenGL resources..." << std::endl;
    std::cout.flush();
    ocean.initializeGL();
    std::cout << "Ocean OpenGL resources initialized" << std::endl;
    std::cout.flush();
    
    // Configure OpenGL
    glEnable(GL_DEPTH_TEST);
    glViewport(0, 0, width, height);
    
    std::cout << "Ocean simulation initialized with " << (ocean.isUsingFFT() ? "FFT" : "direct calculation") << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  WASD - Move camera" << std::endl;
    std::cout << "  Space/Ctrl - Move up/down" << std::endl;
    std::cout << "  Mouse - Look around" << std::endl;
    std::cout << "  F - Toggle FFT/Direct calculation" << std::endl;
    std::cout << "  ESC - Exit" << std::endl;
    
    lastPerfTime = glfwGetTime();
    
    return true;
}

void Application::mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    Application* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (!app) return;
    
    if (app->firstMouse) {
        app->lastX = xpos;
        app->lastY = ypos;
        app->firstMouse = false;
    }
    
    float xoffset = xpos - app->lastX;
    float yoffset = app->lastY - ypos;
    
    app->lastX = xpos;
    app->lastY = ypos;
    
    app->camera.processMouseMovement(xoffset, yoffset);
}

void Application::processInput() {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    
    float speed = 25.0f;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.processKeyboard(0, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.processKeyboard(1, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.processKeyboard(2, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.processKeyboard(3, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        camera.position.y += speed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        camera.position.y -= speed * deltaTime;
    
    // Handle FFT toggle
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS && !fKeyPressed) {
        ocean.setUseFFT(!ocean.isUsingFFT());
        std::cout << "Switched to " << (ocean.isUsingFFT() ? "FFT" : "direct calculation") << " mode" << std::endl;
        fKeyPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_RELEASE) {
        fKeyPressed = false;
    }
}

void Application::run() {
    // Main render loop
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        
        processInput();
        
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // Update ocean waves
        ocean.evaluateWaves(currentFrame * 0.3f);  // Slower animation
        
        // Set up matrices
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)width / (float)height, 0.1f, 1000.0f);
        glm::mat4 view = camera.getViewMatrix();
        glm::mat4 model = glm::scale(glm::mat4(1.0f), glm::vec3(1.0f, 1.0f, 1.0f));
        
        glm::vec3 lightPos(0.0f, 100.0f, 100.0f);
        
        // Performance monitoring
        frameCount++;
        timeAccumulator += deltaTime;
        if (timeAccumulator >= 1.0f) {
            float fps = frameCount / timeAccumulator;
            std::cout << "FPS: " << fps << " (" << (ocean.isUsingFFT() ? "FFT" : "Direct") << " mode)" << std::endl;
            frameCount = 0;
            timeAccumulator = 0;
        }
        
        // Debug: Print camera position every 180 frames
        static int frameCounter = 0;
        if (++frameCounter % 180 == 0) {
            std::cout << "Camera pos: " << camera.position.x << ", " 
                     << camera.position.y << ", " << camera.position.z << std::endl;
        }
        
        // Render ocean
        ocean.render(projection, view, model, lightPos);
        
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
}

