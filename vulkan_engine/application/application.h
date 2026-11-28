#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <memory>

#include "../vulkan/vulkan_context.h"

namespace vulkan_engine
{
	class Application
	{
	public:
		Application(const unsigned int width, const unsigned int height, const char* title);
		Application(Application&) = delete;
		Application& operator=(Application&) = delete;
		~Application() = default;

		void init();
		void run();
		void cleanup();

		static GLFWwindow* getWindow() { return m_window; }

	private:
		inline static GLFWwindow* m_window = nullptr;
		std::unique_ptr<vulkan::VulkanContext> vulkan_context;
	};
}