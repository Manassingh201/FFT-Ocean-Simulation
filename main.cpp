#include "Application.h"
#include <iostream>
#include <exception>

int main() {
    std::cout << "Starting application..." << std::endl;
    std::cout.flush();
    
    try {
        std::cout << "Creating Application object..." << std::endl;
        std::cout.flush();
        Application app(1200, 800);
        
        std::cout << "Initializing application..." << std::endl;
        std::cout.flush();
        if (!app.initialize()) {
            std::cerr << "Failed to initialize application" << std::endl;
            std::cerr.flush();
            return -1;
        }
        
        std::cout << "Running application..." << std::endl;
        std::cout.flush();
        app.run();
        
        std::cout << "Application exited normally." << std::endl;
        std::cout.flush();
    } catch (const std::exception& e) {
        std::cerr << "Exception caught: " << e.what() << std::endl;
        std::cerr.flush();
        return -1;
    } catch (...) {
        std::cerr << "Unknown exception caught!" << std::endl;
        std::cerr.flush();
        return -1;
    }
    
    return 0;
}

