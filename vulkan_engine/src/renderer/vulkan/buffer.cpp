#include "buffer.h"

#include "vulkan_context.h"

#include <stdexcept>
#include <cstring>

namespace vulkan_engine
{
	namespace vulkan
	{
		Buffer::Buffer(VulkanContext& _vulkan_context) : vulkan_context(_vulkan_context) {}

		Buffer::~Buffer()
		{
			cleanup();
		}

		void Buffer::init(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties)
		{
			VkBufferCreateInfo buffer_create_info{};
			buffer_create_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
			buffer_create_info.size = size;
			buffer_create_info.usage = usage;
			//buffer_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

			VkResult result = vkCreateBuffer(vulkan_context.get_logical_device(), &buffer_create_info, nullptr, &m_buffer);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create buffer!");
			}

			VkMemoryRequirements memory_reqs{};
			vkGetBufferMemoryRequirements(vulkan_context.get_logical_device(), m_buffer, &memory_reqs);

			VkMemoryAllocateInfo allocate_info{};
			allocate_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
			allocate_info.allocationSize = memory_reqs.size;
			allocate_info.memoryTypeIndex = find_memory_type(memory_reqs.memoryTypeBits, properties);

			result = vkAllocateMemory(vulkan_context.get_logical_device(), &allocate_info, nullptr, &m_buffer_memory);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to allocate memory!");
			}

			result = vkBindBufferMemory(vulkan_context.get_logical_device(), m_buffer, m_buffer_memory, 0);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to bind buffer memory!");
			}

		}

		void Buffer::upload(const void* data, VkDeviceSize size)
		{
			void* data_to_map = nullptr;
			VkResult result = vkMapMemory(
				vulkan_context.get_logical_device(),
				m_buffer_memory,
				0,
				size,
				0,
				&data_to_map);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to map memory!");
			}

			std::memcpy(data_to_map, data, size);

			vkUnmapMemory(vulkan_context.get_logical_device(), m_buffer_memory);
		}

		void Buffer::cleanup()
		{
			if (m_buffer != VK_NULL_HANDLE)
			{
				vkDestroyBuffer(vulkan_context.get_logical_device(), m_buffer, nullptr);
				m_buffer = VK_NULL_HANDLE;
			}

			if (m_buffer_memory != VK_NULL_HANDLE)
			{
				vkFreeMemory(vulkan_context.get_logical_device(), m_buffer_memory, nullptr);
				m_buffer_memory = VK_NULL_HANDLE;
			}
		}

		uint32_t Buffer::find_memory_type(
			uint32_t type_filter,
			VkMemoryPropertyFlags properties)
		{
			VkPhysicalDeviceMemoryProperties memory_properties{};

			vkGetPhysicalDeviceMemoryProperties(
				vulkan_context.get_physical_device(),
				&memory_properties
			);

			for (uint32_t i = 0;
				i < memory_properties.memoryTypeCount; i++)
			{
				if ((type_filter & (1u << i)) &&
					(memory_properties.memoryTypes[i].propertyFlags
						& properties) == properties)
				{
					return i;
				}
			}

			throw std::runtime_error("Failed to find suitable memory type");
		}
	}
}