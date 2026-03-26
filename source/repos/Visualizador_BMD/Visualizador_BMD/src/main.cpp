#include "Application.h"
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        Application app;
        if (!app.Initialize(1600, 900, "MU Online BMD Viewer")) {
            std::cerr << "Failed to initialize application" << std::endl;
            return -1;
        }
        app.Run();
    }
    catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return -1;
    }
    return 0;
}
