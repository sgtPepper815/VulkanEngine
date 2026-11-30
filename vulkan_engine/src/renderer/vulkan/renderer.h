#pragma once
#include <cstdint>
#include <vector>

#include <vulkan/vulkan.h>

namespace vulkan_engine
{
	namespace vulkan
	{
		class VulkanContext;
		class Swapchain;
		class Pipeline;
		class Buffer;

		class Renderer
		{
		public:
			Renderer(VulkanContext& _vulkan_context, Swapchain& _swapchain, Pipeline& _pipeline, Buffer& _vertex_buffer);
			Renderer(Renderer&) = delete;
			Renderer& operator=(Renderer&) = delete;
			~Renderer();

			void init();
			void cleanup();

			void recreate_swapchain();
			void create_render_finished_semaphores();
			void destroy_render_finished_semaphores();

			void create_command_pool();
			void create_command_buffer();
			void create_synchronization();
			void record_command_buffer(uint32_t image_index);
			void render();

		private:
			VulkanContext& vulkan_context;
			Swapchain& swapchain;
			Pipeline& pipeline;

			Buffer& vertex_buffer;

			VkCommandPool m_command_pool;
			VkCommandBuffer m_command_buffer;
			VkSemaphore m_image_available_semaphore;
			std::vector<VkSemaphore> m_render_finished_semaphores;
			VkFence m_in_flight_fence;
		};
	}
}