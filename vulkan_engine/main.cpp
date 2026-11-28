#include <iostream>
#include "application/application.h"

int main()
{
    try
    {
        vulkan_engine::Application app(1280, 720, "Vulkan Engine");

        app.init();
        app.run();
        app.cleanup();
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}