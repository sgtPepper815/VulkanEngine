#include "application.h"
#include "../vulkan/vulkan_context.h"

#include <iostream>

namespace vulkan_engine
{
	Application::Application(const unsigned int width, const unsigned int height, const char* title)
	{
		if (!glfwInit())
		{
			std::cout << "Could not init GLFW!" << " " << __FUNCTION__ << std::endl;
			glfwTerminate();
			return;
		}

		if (!glfwVulkanSupported())
		{
			std::cout << "Vulkan is not supported on this system! " << " " << __FUNCTION__ << std::endl;
			glfwTerminate();
			return;
		}

		uint32_t apiVersion = VK_API_VERSION_1_0;
		vkEnumerateInstanceVersion(&apiVersion);

		if (apiVersion < VK_API_VERSION_1_4)
		{
			std::cout << "Vulkan 1.4 is not supported on this system! " << " " << __FUNCTION__ << std::endl;
			glfwTerminate();
			return;
		}

		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

		m_window = glfwCreateWindow(width, height, title, nullptr, nullptr);

		if (!m_window)
		{
			std::cout << "Could not create GLFW window!" << " " << __FUNCTION__ << std::endl;
			glfwTerminate();
			return;
		}

	}

	void Application::init()
	{
		vulkan_context = std::make_unique<vulkan::VulkanContext>();
		vulkan_context->init_vulkan();
	}

	void Application::run()
	{
		while (!glfwWindowShouldClose(m_window))
		{
			glfwPollEvents();
			vulkan_context->render();
		}
	}

	void Application::cleanup()
	{
		vulkan_context.reset();
		glfwDestroyWindow(m_window);
		glfwTerminate();
	}
}

