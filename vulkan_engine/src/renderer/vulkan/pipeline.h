#pragma once

#include <vulkan/vulkan.h>

namespace vulkan_engine
{
	namespace vulkan
	{
		class VulkanContext;
		class Swapchain;

		class Pipeline
		{
		public:
			Pipeline(VulkanContext& _vulkan_context, Swapchain& _swapchain);
			Pipeline(Pipeline&) = delete;
			Pipeline& operator=(Pipeline&) = delete;
			~Pipeline();

			void init();
			void cleanup();
			void create_pipeline();

			VkPipeline get_handle() { return m_graphics_pipeline;  }

		private:
			VulkanContext& vulkan_context;
			Swapchain& swapchain;
			VkPipelineLayout m_pipeline_layout = VK_NULL_HANDLE;
			VkPipeline m_graphics_pipeline = VK_NULL_HANDLE;

			VkShaderModule m_vertex_shader_module;
			VkShaderModule m_frag_shader_module;

		};
	}
}