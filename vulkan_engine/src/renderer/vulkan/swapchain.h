#pragma once

#include <vector>

#include <vulkan/vulkan.h>

namespace vulkan_engine
{
	namespace vulkan
	{
		// forward declaration
		class VulkanContext;

		class Swapchain
		{
		public:
			explicit Swapchain(VulkanContext& vulkan_context);
			Swapchain(Swapchain&) = delete;
			Swapchain& operator=(Swapchain&) = delete;
			~Swapchain();

			void init();
			void cleanup();

			void create_swapchain();
			void create_imageview();

			VkSwapchainKHR get_handle() { return m_swapchain; }
			VkFormat get_format() { return m_swapchain_format; }
			VkExtent2D get_extent() { return m_swapchain_extent; }
			std::vector<VkImage> get_images() { return m_swapchain_images; }
			std::vector<VkImageView> get_imageviews() { return m_swapchain_image_views; }

		private:
			VulkanContext& vulkan_context;

			VkSwapchainKHR m_swapchain{};
			VkFormat m_swapchain_format{};
			VkExtent2D m_swapchain_extent{};

			std::vector<VkImage> m_swapchain_images;
			std::vector<VkImageView> m_swapchain_image_views;

		};
	}
}