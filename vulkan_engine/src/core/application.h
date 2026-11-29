#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <memory>

#include "../renderer/vulkan/vulkan_context.h"
#include "window.h"

namespace vulkan_engine
{
	class Application
	{
	public:
		Application(uint32_t width, uint32_t height, const char* title);
		Application(Application&) = delete;
		Application& operator=(Application&) = delete;
		~Application() = default;

		void init();
		void run();
		void cleanup();

	private:
		std::unique_ptr<Window> glfw_window;
		std::unique_ptr<vulkan::VulkanContext> vulkan_context;
	};
}