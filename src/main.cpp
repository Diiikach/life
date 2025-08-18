#include "Canvas.h"
#include <iostream>
#include "Logger.h"

int main(int argc, char* argv[]) {
    Canvas canvas(1500, 1000, "Pixel Canvas Demo");
    // debugLog.setMode(true); // Ensure debug logging is active from the start
    
    if (!canvas.init()) {
        std::cerr << "Failed to initialize canvas!" << std::endl;
        return -1;
    }
    
    std::cout << "Pixel Canvas initialized successfully!" << std::endl;
    std::cout << "Press ESC to exit" << std::endl;
    
    canvas.run();
    
    return 0;
}



