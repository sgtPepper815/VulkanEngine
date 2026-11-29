#include "vulkan_context.h"
#include "../core/application.h"

#include <iostream>

namespace vulkan_engine
{
	namespace vulkan
	{
		VulkanContext::VulkanContext(GLFWwindow* window) : glfw_window(window) {};

		VulkanContext::~VulkanContext()
		{
			vkDeviceWaitIdle(m_logical_device);

			m_renderer.reset();
			m_pipeline.reset();
			m_swapchain.reset();

			vkDestroyDevice(m_logical_device, nullptr);
			vkDestroySurfaceKHR(m_instance, m_window_surface, nullptr);
			vkDestroyInstance(m_instance, nullptr);
		}

		void VulkanContext::init_vulkan()
		{
			this->create_instance();
			this->setup_debugger();
			this->create_surface();
			this->pick_physical_device();
			this->create_logical_device();

			m_swapchain = std::make_unique<Swapchain>(*this);
			m_swapchain->create_swapchain();
			m_swapchain->create_imageview();

			m_pipeline = std::make_unique<Pipeline>(*this, *m_swapchain);
			m_pipeline->create_pipeline();

			m_renderer = std::make_unique<Renderer>(*this, *m_swapchain, *m_pipeline);
			m_renderer->create_command_pool();
			m_renderer->create_command_buffer();
			m_renderer->create_synchronization();
		}

		void VulkanContext::create_instance()
		{
			VkApplicationInfo vk_AppInfo{};
			vk_AppInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
			vk_AppInfo.pNext = nullptr;
			vk_AppInfo.pApplicationName = "Vulkan Engine";
			vk_AppInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
			vk_AppInfo.apiVersion = VK_API_VERSION_1_4;

			// check for glfw extensions
			uint32_t glfw_extension_count = 0;
			const char** glfw_extensions = glfwGetRequiredInstanceExtensions(&glfw_extension_count);

			for (int i = 0; i < glfw_extension_count; i++)
			{
				if (glfwExtensionSupported(glfw_extensions[i]) != 0)
				{
					std::cout << glfw_extensions[i] << " not supported! " << __FUNCTION__ << std::endl;
					return;
				}
			}

			// check if validation layer supported
			uint32_t layer_count = 0;
			vkEnumerateInstanceLayerProperties(&layer_count, nullptr);
			std::vector<VkLayerProperties> available_layers(layer_count);
			vkEnumerateInstanceLayerProperties(&layer_count, available_layers.data());

			for (const char* layer_name : validation_layers)
			{
				bool layer_found = false;

				for (const auto& layer_properties : available_layers)
				{
					if (strcmp(layer_name, layer_properties.layerName))
					{
						layer_found = true;
						break;
					}
				}

				if (layer_found == false)
				{
					std::cout << "Required layer not supported: " << layer_name << std::endl;
					return;
				}
			}

			VkInstanceCreateInfo vk_iCI{};
			vk_iCI.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
			vk_iCI.pNext = nullptr;
			vk_iCI.flags = {};
			vk_iCI.pApplicationInfo = &vk_AppInfo;
			vk_iCI.enabledExtensionCount = glfw_extension_count;
			vk_iCI.ppEnabledExtensionNames = glfw_extensions;
			if (enable_validation_layers)
			{
				vk_iCI.enabledLayerCount = validation_layers.size();
				vk_iCI.ppEnabledLayerNames = validation_layers.data();
			}

			VkResult result = vkCreateInstance(&vk_iCI, nullptr, &m_instance);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Could not create vulkan instance: !");
			}
		}

		void VulkanContext::setup_debugger()
		{

		}

		void VulkanContext::create_surface()
		{
			glfwCreateWindowSurface(m_instance, glfw_window, nullptr, &m_window_surface);
		}

		void VulkanContext::pick_physical_device()
		{
			uint32_t physical_count;
			vkEnumeratePhysicalDevices(m_instance, &physical_count, nullptr);

			if (physical_count == 0)
			{
				std::cout << "No Vulkan compatible GPU found! " << __FUNCTION__ << std::endl;
			}

			std::vector<VkPhysicalDevice> physical_devices(physical_count);
			vkEnumeratePhysicalDevices(m_instance, &physical_count, physical_devices.data());

			// TODO check for queue families, swapchain support and required extensions

			for (int i = 0; i < physical_count; i++)
			{
				VkPhysicalDeviceProperties properties{};
				vkGetPhysicalDeviceProperties(physical_devices[i], &properties);
				VkPhysicalDeviceFeatures2 features{};
				features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
				vkGetPhysicalDeviceFeatures2(physical_devices[i], &features);

				if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU
					&& features.features.geometryShader
					&& properties.apiVersion >= VK_API_VERSION_1_4)
				{
					m_physical_device = physical_devices[i];
					std::cout << "GPU: " << properties.deviceName << std::endl;
					break;
				}
			}

			if (m_physical_device == VK_NULL_HANDLE)
			{
				std::cout << "No suitable GPU found! " << __FUNCTION__ << std::endl;
				return;
			}
		}

		void VulkanContext::create_logical_device()
		{
			uint32_t queue_family_properties_count = 0;
			vkGetPhysicalDeviceQueueFamilyProperties(m_physical_device, &queue_family_properties_count, nullptr);
			std::vector<VkQueueFamilyProperties> queue_family_properties(queue_family_properties_count);
			vkGetPhysicalDeviceQueueFamilyProperties(m_physical_device, &queue_family_properties_count, queue_family_properties.data());

			for (uint32_t i = 0; i < queue_family_properties_count; ++i) {
				if (queue_family_properties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
					m_graphics_queue_family_index = i;
					break;
				}
			}

			if (!m_graphics_queue_family_index.has_value())
			{
				std::cout << "No graphics queue family found! " << __FUNCTION__ << std::endl;
				return;
			}

			float queue_priority = 1.0f;

			VkDeviceQueueCreateInfo queue_create_info{};
			queue_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
			queue_create_info.queueFamilyIndex = m_graphics_queue_family_index.value();
			queue_create_info.queueCount = 1;
			queue_create_info.pQueuePriorities = &queue_priority;

			const char* device_extensions[] = {
				VK_KHR_SWAPCHAIN_EXTENSION_NAME
			};

			// enable dynamic rendering
			VkPhysicalDeviceVulkan13Features features{};
			features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
			features.dynamicRendering = VK_TRUE;

			VkDeviceCreateInfo logical_device_create_info{};
			logical_device_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
			logical_device_create_info.pNext = &features;
			logical_device_create_info.queueCreateInfoCount = 1;
			logical_device_create_info.pQueueCreateInfos = &queue_create_info;
			logical_device_create_info.enabledExtensionCount = 1;
			logical_device_create_info.ppEnabledExtensionNames = device_extensions;

			VkResult result = vkCreateDevice(m_physical_device, &logical_device_create_info, nullptr, &m_logical_device);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Could not create vulkan logical device!");
			}

			vkGetDeviceQueue(
				m_logical_device,
				m_graphics_queue_family_index.value(),
				0,
				&m_graphics_queue
			);
		}

		void VulkanContext::render()
		{
			m_renderer->render();
		}

	}
		
}

