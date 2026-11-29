#include "swapchain.h"
#include "vulkan_context.h"

#include <vector>
#include <stdexcept>

namespace vulkan_engine
{
	namespace vulkan
	{

		Swapchain::Swapchain(VulkanContext& _vulkan_context) : vulkan_context(_vulkan_context) {}

		Swapchain::~Swapchain()
		{
			cleanup();
		}

		void Swapchain::init()
		{
			create_swapchain();
			create_imageview();
		}

		void Swapchain::cleanup()
		{

			const auto device = vulkan_context.get_logical_device();

			if (device == VK_NULL_HANDLE)
				return;

			for (auto view : m_swapchain_image_views)
			{
				vkDestroyImageView(device, view, nullptr);
			}

			vkDestroySwapchainKHR(device, m_swapchain, nullptr);
		}

		void Swapchain::create_swapchain()
		{
			VkSurfaceCapabilitiesKHR surface_capabilities;
			vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
				vulkan_context.get_physical_device(), 
				vulkan_context.get_window_surface(), 
				&surface_capabilities);

			m_swapchain_extent = surface_capabilities.currentExtent;

			uint32_t format_count = 0;

			vkGetPhysicalDeviceSurfaceFormatsKHR(
				vulkan_context.get_physical_device(),
				vulkan_context.get_window_surface(),
				&format_count, 
				nullptr
			);

			std::vector<VkSurfaceFormatKHR> formats(format_count);

			vkGetPhysicalDeviceSurfaceFormatsKHR(
				vulkan_context.get_physical_device(),
				vulkan_context.get_window_surface(),
				&format_count, 
				formats.data()
			);

			if (formats.empty())
			{
				throw std::runtime_error("No supported surface formats!");
			}

			VkSurfaceFormatKHR m_surface_format = formats[0];

			m_swapchain_format = m_surface_format.format;

			for (const auto& format : formats) {
				if (format.format == VK_FORMAT_B8G8R8A8_SRGB &&
					format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
					m_surface_format = format;
					break;
				}
			}

			uint32_t present_mode_count = 0;

			vkGetPhysicalDeviceSurfacePresentModesKHR(
				vulkan_context.get_physical_device(),
				vulkan_context.get_window_surface(),
				&present_mode_count, 
				nullptr
			);

			std::vector<VkPresentModeKHR> present_modes(present_mode_count);

			vkGetPhysicalDeviceSurfacePresentModesKHR(
				vulkan_context.get_physical_device(),
				vulkan_context.get_window_surface(),
				&present_mode_count, 
				present_modes.data()
			);

			VkSwapchainCreateInfoKHR swapchain_create_info{};
			swapchain_create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
			swapchain_create_info.surface = vulkan_context.get_window_surface();
			swapchain_create_info.minImageCount = surface_capabilities.minImageCount;
			swapchain_create_info.imageFormat = m_swapchain_format;
			swapchain_create_info.imageColorSpace = m_surface_format.colorSpace;
			swapchain_create_info.imageExtent = m_swapchain_extent;
			swapchain_create_info.imageArrayLayers = 1;
			swapchain_create_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
			swapchain_create_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
			swapchain_create_info.queueFamilyIndexCount = 0;
			swapchain_create_info.pQueueFamilyIndices = nullptr;
			swapchain_create_info.preTransform = surface_capabilities.currentTransform;
			swapchain_create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
			swapchain_create_info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
			swapchain_create_info.clipped = VK_TRUE;
			swapchain_create_info.oldSwapchain = VK_NULL_HANDLE;

			VkResult result = vkCreateSwapchainKHR(
				vulkan_context.get_logical_device(), 
				&swapchain_create_info, 
				nullptr, 
				&m_swapchain);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Could not create vulkan swapchain!");
			}

			uint32_t image_count = 0;

			vkGetSwapchainImagesKHR(
				vulkan_context.get_logical_device(),
				m_swapchain,
				&image_count,
				nullptr
			);

			m_swapchain_images.resize(image_count);

			vkGetSwapchainImagesKHR(
				vulkan_context.get_logical_device(),
				m_swapchain,
				&image_count,
				m_swapchain_images.data()
			);
		}

		void Swapchain::create_imageview()
		{
			m_swapchain_image_views.resize(m_swapchain_images.size());

			for (size_t i = 0; i < m_swapchain_images.size(); i++)
			{
				VkImageViewCreateInfo imageview_create_info{};
				imageview_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
				imageview_create_info.image = m_swapchain_images[i];
				imageview_create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
				imageview_create_info.format = m_swapchain_format;
				imageview_create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
				imageview_create_info.subresourceRange.baseMipLevel = 0;
				imageview_create_info.subresourceRange.levelCount = 1;
				imageview_create_info.subresourceRange.baseArrayLayer = 0;
				imageview_create_info.subresourceRange.layerCount = 1;

				VkResult result = vkCreateImageView(vulkan_context.get_logical_device(), &imageview_create_info, nullptr, &m_swapchain_image_views[i]);

				if (result != VK_SUCCESS)
				{
					throw std::runtime_error("Could not create image view!");
				}
			}
		}

	}
}
