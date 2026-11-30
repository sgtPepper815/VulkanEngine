#pragma once
#include "swapchain.h"
#include "pipeline.h"
#include "renderer.h"
#include "buffer.h"

#include <vector>
#include <memory>
#include <optional>

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>


#ifdef NDEBUG
constexpr bool enable_validation_layers = false;
#else
constexpr bool enable_validation_layers = true;
#endif

namespace vulkan_engine
{
	namespace vulkan
	{
		class VulkanContext
		{
		public:
			VulkanContext(GLFWwindow* window);
			VulkanContext(VulkanContext&) = delete;
			VulkanContext& operator=(VulkanContext&) = delete;

			~VulkanContext();

			void init_vulkan();

			void create_instance();
			void setup_debugger();
			void create_surface();
			void pick_physical_device();
			void create_logical_device();
			void render();

			GLFWwindow* get_window() { return glfw_window; }

			VkPhysicalDevice get_physical_device() { return m_physical_device; }
			VkSurfaceKHR get_window_surface() { return m_window_surface; }
			VkDevice get_logical_device() { return m_logical_device; }

			std::optional<uint32_t> get_graphics_queue_family_index() { return m_graphics_queue_family_index; }
			VkQueue get_graphics_queue() { return m_graphics_queue;  }

		private:
			GLFWwindow* glfw_window = nullptr;

			std::unique_ptr<Swapchain> m_swapchain;
			std::unique_ptr<Pipeline> m_pipeline;
			std::unique_ptr<Renderer> m_renderer;
			std::unique_ptr<Buffer> m_buffer;

			VkInstance m_instance = VK_NULL_HANDLE;
			VkSurfaceKHR m_window_surface = VK_NULL_HANDLE;
			VkPhysicalDevice m_physical_device = VK_NULL_HANDLE;
			VkDevice m_logical_device = VK_NULL_HANDLE;
			std::vector<VkImageView> image_views;

			std::optional<uint32_t> m_graphics_queue_family_index;
			VkQueue m_graphics_queue{};

			const std::vector<char const*> validation_layers = {
				"VK_LAYER_KHRONOS_validation"
			};


		};
	}
}