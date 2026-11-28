#pragma once
#include <vector>

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>

#include <optional>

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
			VulkanContext() = default;
			VulkanContext(VulkanContext&) = delete;
			VulkanContext& operator=(VulkanContext&) = delete;

			~VulkanContext();

			void init_vulkan();

			void create_instance();
			void setup_debugger();
			void create_surface();
			void pick_physical_device();
			void create_logical_device();
			void create_swapchain();
			void create_imageview();
			void create_graphics_pipeline();
			void create_command_pool();
			void create_command_buffer();
			void create_synchronization();
			void record_command_buffer(uint32_t image_index);
			void render();

		private:
			VkInstance m_instance = VK_NULL_HANDLE;
			VkSurfaceKHR m_window_surface = VK_NULL_HANDLE;
			VkPhysicalDevice m_physical_device = VK_NULL_HANDLE;
			VkDevice m_logical_device = VK_NULL_HANDLE;
			VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
			std::vector<VkImageView> image_views;

			std::optional<uint32_t> m_graphics_queue_family_index;
			VkQueue m_graphics_queue{};

			VkExtent2D m_swapchain_extent{};
			std::vector<VkImage> m_swapchain_images;
			std::vector<VkImageView> m_swapchain_image_views;
			VkFormat m_swapchain_format{};

			VkPipelineLayout m_pipeline_layout = VK_NULL_HANDLE;
			VkPipeline m_graphics_pipeline = VK_NULL_HANDLE;

			VkShaderModule m_vertex_shader_module;
			VkShaderModule m_frag_shader_module;

			VkCommandPool m_command_pool{};
			VkCommandBuffer m_command_buffer{};

			VkSemaphore m_image_available_semaphore{};
			std::vector<VkSemaphore> m_render_finished_semaphores;
			VkFence m_in_flight_fence{};

			const std::vector<char const*> validation_layers = {
				"VK_LAYER_KHRONOS_validation"
			};


		};
	}
}