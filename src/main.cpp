#include "Canvas.h"
#include <iostream>

int main(int argc, char* argv[]) {
    Canvas canvas(800, 600, "Pixel Canvas Demo");
    
    if (!canvas.init()) {
        std::cerr << "Failed to initialize canvas!" << std::endl;
        return -1;
    }
    
    std::cout << "Pixel Canvas initialized successfully!" << std::endl;
    std::cout << "Press ESC to exit" << std::endl;
    
    canvas.run();
    
    return 0;
}



