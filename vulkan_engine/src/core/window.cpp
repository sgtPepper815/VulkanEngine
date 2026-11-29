#include "window.h"

#include <iostream>

namespace vulkan_engine
{
	Window::Window(uint32_t width, uint32_t height, const char* title)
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
		//glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

		m_window = glfwCreateWindow(width, height, title, nullptr, nullptr);

		if (!m_window)
		{
			std::cout << "Could not create GLFW window!" << " " << __FUNCTION__ << std::endl;
			glfwTerminate();
			return;
		}
	}

	Window::~Window()
	{
		glfwDestroyWindow(m_window);
		glfwTerminate();
	}

	bool Window::should_close() const
	{
		return glfwWindowShouldClose(m_window);
	}

	void Window::poll_events()
	{
		glfwPollEvents();
	}

	GLFWwindow* Window::get_handle()
	{
		return m_window;
	}

}

