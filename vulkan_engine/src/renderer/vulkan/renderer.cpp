#include "renderer.h"
#include "vulkan_context.h"
#include "swapchain.h"
#include "pipeline.h"
#include "buffer.h"

#include <stdexcept>

namespace vulkan_engine
{
	namespace vulkan
	{
		Renderer::Renderer(VulkanContext& _vulkan_context, Swapchain& _swapchain, Pipeline& _pipeline, Buffer& _vertex_buffer) 
			: vulkan_context(_vulkan_context), 
			swapchain(_swapchain), 
			pipeline(_pipeline), 
			vertex_buffer(_vertex_buffer) {}

		Renderer::~Renderer()
		{
			cleanup();
		}

		void Renderer::init()
		{
			create_command_pool();
			create_command_buffer();
			create_synchronization();

			const float vertices[] = {
				0.0f, -0.5f,
				0.5f,  0.5f,
			-0.5f,  0.5f
			};

			vertex_buffer.init(
				sizeof(vertices),
				VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
				VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
				VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
			);

			vertex_buffer.upload(vertices, sizeof(vertices));
		}

		void Renderer::cleanup()
		{
			vkDestroySemaphore(vulkan_context.get_logical_device(), m_image_available_semaphore, nullptr);

			for (auto semaphore : m_render_finished_semaphores)
			{
				vkDestroySemaphore(vulkan_context.get_logical_device(), semaphore, nullptr);
			}

			vkDestroyFence(vulkan_context.get_logical_device(), m_in_flight_fence, nullptr);

			vkDestroyCommandPool(vulkan_context.get_logical_device(), m_command_pool, nullptr);
		}

		void Renderer::recreate_swapchain()
		{
			int width = 0, height = 0;

			glfwGetFramebufferSize(vulkan_context.get_window(), &width, &height);

			while (width == 0 || height == 0)
			{
				if (glfwWindowShouldClose(vulkan_context.get_window()))
					return;

				glfwWaitEvents();
				glfwGetFramebufferSize(vulkan_context.get_window(), &width, &height);
			}

			vkDeviceWaitIdle(vulkan_context.get_logical_device());

			pipeline.cleanup();
			destroy_render_finished_semaphores();
			swapchain.cleanup();

			swapchain.init();
			pipeline.init();
			create_render_finished_semaphores();

		}

		void Renderer::create_render_finished_semaphores()
		{
			m_render_finished_semaphores.resize(swapchain.get_images().size());

			VkSemaphoreCreateInfo semaphore_create_info{};
			semaphore_create_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

			for (auto& semaphore : m_render_finished_semaphores)
			{
				VkResult result = vkCreateSemaphore(
					vulkan_context.get_logical_device(),
					&semaphore_create_info, 
					nullptr, 
					&semaphore
				);

				if (result != VK_SUCCESS)
				{
					throw std::runtime_error("Failed to create semaphore!");
				}
			}
		}

		void Renderer::destroy_render_finished_semaphores()
		{
			const auto device = vulkan_context.get_logical_device();

			for (auto semaphore : m_render_finished_semaphores)
			{
				vkDestroySemaphore(device, semaphore, nullptr);
			}

			m_render_finished_semaphores.clear();
		}

		void Renderer::create_command_pool()
		{
			VkCommandPoolCreateInfo command_pool_create_info{};
			command_pool_create_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
			command_pool_create_info.queueFamilyIndex = vulkan_context.get_graphics_queue_family_index().value();
			command_pool_create_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

			VkResult result = vkCreateCommandPool(
				vulkan_context.get_logical_device(),
				&command_pool_create_info,
				nullptr,
				&m_command_pool
			);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create command pool!");

			}
		}

		void Renderer::create_command_buffer()
		{
			VkCommandBufferAllocateInfo allocate_info{};
			allocate_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
			allocate_info.commandPool = m_command_pool;
			allocate_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
			allocate_info.commandBufferCount = 1;

			VkResult result = vkAllocateCommandBuffers(
				vulkan_context.get_logical_device(),
				&allocate_info,
				&m_command_buffer
			);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to allocate command buffer!");
			}
		}
		void Renderer::create_synchronization()
		{
			VkSemaphoreCreateInfo semaphore_create_info{};
			semaphore_create_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

			VkFenceCreateInfo fence_create_info{};
			fence_create_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
			fence_create_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;

			VkResult result = vkCreateSemaphore(
				vulkan_context.get_logical_device(),
				&semaphore_create_info,
				nullptr,
				&m_image_available_semaphore
			);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create semaphore!");
			}

			m_render_finished_semaphores.resize(swapchain.get_images().size());

			for (auto& semaphore : m_render_finished_semaphores)
			{
				result = vkCreateSemaphore(
					vulkan_context.get_logical_device(),
					&semaphore_create_info,
					nullptr,
					&semaphore
				);

				if (result != VK_SUCCESS)
				{
					throw std::runtime_error("Failed to create semaphore!");
				}
			}

			result = vkCreateFence(
				vulkan_context.get_logical_device(),
				&fence_create_info,
				nullptr,
				&m_in_flight_fence
			);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create fence!");
			}
		}

		void Renderer::record_command_buffer(uint32_t image_index)
		{
			VkCommandBufferBeginInfo begin_info{};
			begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

			VkResult result = vkBeginCommandBuffer(
				m_command_buffer,
				&begin_info
			);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to begin command buffer!");
			}

			VkImageMemoryBarrier barrier{};
			barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
			barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.image = swapchain.get_images()[image_index];
			barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			barrier.subresourceRange.baseMipLevel = 0;
			barrier.subresourceRange.levelCount = 1;
			barrier.subresourceRange.baseArrayLayer = 0;
			barrier.subresourceRange.layerCount = 1;
			barrier.srcAccessMask = 0;
			barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

			vkCmdPipelineBarrier(
				m_command_buffer,
				VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
				VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
				0,
				0, nullptr,
				0, nullptr,
				1, &barrier
			);

			VkClearValue clear_color{};
			clear_color.color = { { 0.0f, 0.0f, 0.0f, 1.0f } };

			VkRenderingAttachmentInfo color_attachment{};
			color_attachment.sType =
				VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;

			color_attachment.imageView =
				swapchain.get_imageviews()[image_index];

			color_attachment.imageLayout =
				VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

			color_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
			color_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
			color_attachment.clearValue = clear_color;

			VkRenderingInfo rendering_info{};
			rendering_info.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;

			rendering_info.renderArea.offset = { 0, 0 };
			rendering_info.renderArea.extent = swapchain.get_extent();

			rendering_info.layerCount = 1;
			rendering_info.colorAttachmentCount = 1;
			rendering_info.pColorAttachments = &color_attachment;

			vkCmdBeginRendering(
				m_command_buffer,
				&rendering_info
			);
			vkCmdBindPipeline(
				m_command_buffer,
				VK_PIPELINE_BIND_POINT_GRAPHICS,
				pipeline.get_handle()
			);

			VkBuffer buffers[] = {
				vertex_buffer.get_handle()
			};

			VkDeviceSize offsets[] = { 0 };

			vkCmdBindVertexBuffers(
				m_command_buffer,
				0,
				1,
				buffers,
				offsets
			);

			vkCmdDraw(m_command_buffer, 3, 1, 0, 0);

			vkCmdEndRendering(m_command_buffer);

			barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

			barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
			barrier.dstAccessMask = 0;

			vkCmdPipelineBarrier(
				m_command_buffer,
				VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
				VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
				0,
				0, nullptr,
				0, nullptr,
				1, &barrier
			);

			if (vkEndCommandBuffer(m_command_buffer) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to end command buffer!");
			}
		}

		void Renderer::render()
		{

			vkWaitForFences(
				vulkan_context.get_logical_device(),
				1,
				&m_in_flight_fence,
				VK_TRUE,
				UINT64_MAX
			);

			uint32_t image_index;

			VkResult result = vkAcquireNextImageKHR(
				vulkan_context.get_logical_device(),
				swapchain.get_handle(),
				UINT64_MAX,
				m_image_available_semaphore,
				VK_NULL_HANDLE,
				&image_index
			);

			if (result == VK_ERROR_OUT_OF_DATE_KHR)
			{
				recreate_swapchain();
			}

			if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
			{
				throw std::runtime_error("Failed to acquire image");
			}

			const bool suboptimal = result == VK_SUBOPTIMAL_KHR;

			vkResetFences(
				vulkan_context.get_logical_device(),
				1,
				&m_in_flight_fence
			);

			vkResetCommandBuffer(m_command_buffer, 0);

			record_command_buffer(image_index);

			VkPipelineStageFlags wait_stage =
				VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

			VkSubmitInfo submit_info{};
			submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

			submit_info.waitSemaphoreCount = 1;
			submit_info.pWaitSemaphores = &m_image_available_semaphore;
			submit_info.pWaitDstStageMask = &wait_stage;

			submit_info.commandBufferCount = 1;
			submit_info.pCommandBuffers = &m_command_buffer;

			submit_info.signalSemaphoreCount = 1;
			submit_info.pSignalSemaphores =
				&m_render_finished_semaphores[image_index];

			if (vkQueueSubmit(
				vulkan_context.get_graphics_queue(),
				1,
				&submit_info,
				m_in_flight_fence
			) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to submit command buffer");
			}

			VkPresentInfoKHR present_info{};
			present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

			present_info.waitSemaphoreCount = 1;
			present_info.pWaitSemaphores = &m_render_finished_semaphores[image_index];
			present_info.swapchainCount = 1;

			const auto swapch_ = swapchain.get_handle();

			present_info.pSwapchains = &swapch_;
			present_info.pImageIndices = &image_index;

			result = vkQueuePresentKHR(vulkan_context.get_graphics_queue(), &present_info);

			if (result == VK_ERROR_OUT_OF_DATE_KHR ||
				result == VK_SUBOPTIMAL_KHR ||
				(result == VK_SUCCESS && suboptimal))
			{
				recreate_swapchain();
			}
			else if (result != VK_SUCCESS)
			{
				throw std::runtime_error(
					"Failed to present swapchain image"
				);
			}
		}
	}
	
}