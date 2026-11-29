#pragma once
#include <cstdint>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

namespace vulkan_engine
{
	class Window
	{
	public:
		Window(uint32_t width, uint32_t height, const char* title);
		~Window();

		bool should_close() const;
		void poll_events();

		GLFWwindow* get_handle();

	private:
		GLFWwindow* m_window = nullptr;
	};
}