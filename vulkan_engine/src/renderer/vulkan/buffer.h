#pragma once

#include <vulkan/vulkan.h>

namespace vulkan_engine
{
	namespace vulkan
	{
		class VulkanContext;

		class Buffer
		{
		public:
			explicit Buffer(VulkanContext& _vulkan_context);
			Buffer(Buffer&) = delete;
			Buffer& operator=(Buffer&) = delete;

			~Buffer();

			void init(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties);
			void upload(const void* data, VkDeviceSize size);
			void cleanup();

			uint32_t find_memory_type(uint32_t type_filter, VkMemoryPropertyFlags properties);

			VkBuffer get_handle() { return m_buffer; }

		private:
			VulkanContext& vulkan_context;

			VkBuffer m_buffer;
			VkDeviceMemory m_buffer_memory;

			
		};


	}
}