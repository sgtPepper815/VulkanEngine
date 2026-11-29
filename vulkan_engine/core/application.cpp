#include "application.h"
#include "../vulkan/vulkan_context.h"

#include <iostream>

namespace vulkan_engine
{
	Application::Application(uint32_t width, uint32_t height, const char* title) 
	{
		glfw_window = std::make_unique<Window>(width, height, title);
	}

	void Application::init()
	{
		vulkan_context = std::make_unique<vulkan::VulkanContext>(glfw_window->get_handle());
		vulkan_context->init_vulkan();
	}

	void Application::run()
	{
		while (!glfw_window->should_close())
		{
			glfw_window->poll_events();
			vulkan_context->render();
		}
	}

	void Application::cleanup()
	{
		vulkan_context.reset();
		glfw_window.reset();
	}
}

