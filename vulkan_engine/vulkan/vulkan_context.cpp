#include "vulkan_context.h"
#include "../application/application.h"
#include "../shader/shader_loader.h"

#include <iostream>

namespace vulkan_engine
{
	namespace vulkan
	{
		VulkanContext::~VulkanContext()
		{
			vkDeviceWaitIdle(m_logical_device);

			vkDestroySemaphore(m_logical_device, m_image_available_semaphore, nullptr);

			for (auto semaphore : m_render_finished_semaphores)
			{
				vkDestroySemaphore(m_logical_device, semaphore, nullptr);
			}

			vkDestroyFence(m_logical_device, m_in_flight_fence, nullptr);

			vkDestroyCommandPool(m_logical_device, m_command_pool, nullptr);
			vkDestroyPipeline(m_logical_device, m_graphics_pipeline, nullptr);
			vkDestroyPipelineLayout(m_logical_device, m_pipeline_layout, nullptr);

			for (auto& view : m_swapchain_image_views)
			{
				vkDestroyImageView(m_logical_device, view, nullptr);
				view = VK_NULL_HANDLE;
			}

			vkDestroySwapchainKHR(m_logical_device, m_swapchain, nullptr);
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
			this->create_swapchain();
			this->create_imageview();
			this->create_graphics_pipeline();
			this->create_command_pool();
			this->create_command_buffer();
			this->create_synchronization();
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
			glfwCreateWindowSurface(m_instance, vulkan_engine::Application::getWindow(), nullptr, &m_window_surface);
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

		void VulkanContext::create_swapchain()
		{
			VkSurfaceCapabilitiesKHR surface_capabilities;
			vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physical_device, m_window_surface, &surface_capabilities);
			m_swapchain_extent = surface_capabilities.currentExtent;

			uint32_t format_count = 0;

			vkGetPhysicalDeviceSurfaceFormatsKHR(
				m_physical_device, m_window_surface, &format_count, nullptr
			);

			std::vector<VkSurfaceFormatKHR> formats(format_count);

			vkGetPhysicalDeviceSurfaceFormatsKHR(
				m_physical_device, m_window_surface, &format_count, formats.data()
			);

			if (formats.empty()) 
			{
				std::cout << "No supported surface formats! " << __FUNCTION__ << std::endl;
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
				m_physical_device, m_window_surface, &present_mode_count, nullptr
			);

			std::vector<VkPresentModeKHR> present_modes(present_mode_count);

			vkGetPhysicalDeviceSurfacePresentModesKHR(
				m_physical_device, m_window_surface,
				&present_mode_count, present_modes.data()
			);

			VkSwapchainCreateInfoKHR swapchain_create_info{};
			swapchain_create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
			swapchain_create_info.surface = m_window_surface;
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

			VkResult result = vkCreateSwapchainKHR(m_logical_device, &swapchain_create_info, nullptr, &m_swapchain);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Could not create vulkan swapchain!");
			}

			uint32_t image_count = 0;

			vkGetSwapchainImagesKHR(
				m_logical_device,
				m_swapchain,
				&image_count,
				nullptr
			);

			m_swapchain_images.resize(image_count);

			vkGetSwapchainImagesKHR(
				m_logical_device,
				m_swapchain,
				&image_count,
				m_swapchain_images.data()
			);

		}

		void VulkanContext::create_imageview()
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

				VkResult result = vkCreateImageView(m_logical_device, &imageview_create_info, nullptr, &m_swapchain_image_views[i]);

				if (result != VK_SUCCESS)
				{
					throw std::runtime_error("Could not create image view!");
				}
			}
		}

		void VulkanContext::create_graphics_pipeline()
		{
			// shader module for vertex shader
			std::vector<uint32_t> vert_shader = load_shader("vert.spv");
			VkShaderModuleCreateInfo vertex_shader_module_create_info{};
			vertex_shader_module_create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
			vertex_shader_module_create_info.codeSize = vert_shader.size() * sizeof(uint32_t);
			vertex_shader_module_create_info.pCode = vert_shader.data();

			vkCreateShaderModule(m_logical_device, &vertex_shader_module_create_info, nullptr, &m_vertex_shader_module);

			// shader module for fragment shader
			std::vector<uint32_t> frag_shader = load_shader("frag.spv");
			VkShaderModuleCreateInfo frag_shader_module_create_info{};
			frag_shader_module_create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
			frag_shader_module_create_info.codeSize = frag_shader.size() * sizeof(uint32_t);
			frag_shader_module_create_info.pCode = frag_shader.data();

			vkCreateShaderModule(m_logical_device, &frag_shader_module_create_info, nullptr, &m_frag_shader_module);

			// shader stages
			VkPipelineShaderStageCreateInfo shader_stages[2] = {};
			shader_stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
			shader_stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
			shader_stages[0].module = m_vertex_shader_module;
			shader_stages[0].pName = "main";
			shader_stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
			shader_stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
			shader_stages[1].module = m_frag_shader_module;
			shader_stages[1].pName = "main";

			VkPipelineVertexInputStateCreateInfo vertex_input{};
			vertex_input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

			VkPipelineInputAssemblyStateCreateInfo input_assembly{};
			input_assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
			input_assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

			VkViewport viewport{};
			viewport.x = 0.0f;
			viewport.y = 0.0f;
			viewport.width = static_cast<float>(m_swapchain_extent.width);
			viewport.height = static_cast<float>(m_swapchain_extent.height);
			viewport.minDepth = 0.0f;
			viewport.maxDepth = 1.0f;

			VkRect2D scissor{};
			scissor.offset = { 0, 0 };
			scissor.extent = m_swapchain_extent;

			VkPipelineViewportStateCreateInfo viewport_state{};
			viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
			viewport_state.viewportCount = 1;
			viewport_state.pViewports = &viewport;
			viewport_state.scissorCount = 1;
			viewport_state.pScissors = &scissor;

			VkPipelineRasterizationStateCreateInfo rasterizer{};
			rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
			rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
			rasterizer.lineWidth = 1.0f;
			rasterizer.cullMode = VK_CULL_MODE_NONE;
			rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;

			VkPipelineMultisampleStateCreateInfo multisampling{};
			multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
			multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

			VkPipelineColorBlendAttachmentState color_blend_attachment{};

			color_blend_attachment.blendEnable = VK_FALSE;

			color_blend_attachment.colorWriteMask =
				VK_COLOR_COMPONENT_R_BIT |
				VK_COLOR_COMPONENT_G_BIT |
				VK_COLOR_COMPONENT_B_BIT |
				VK_COLOR_COMPONENT_A_BIT;

			VkPipelineColorBlendStateCreateInfo color_blending{};
			color_blending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
			color_blending.attachmentCount = 1;
			color_blending.pAttachments = &color_blend_attachment;

			VkPipelineLayoutCreateInfo pipeline_layout_create_info{};
			pipeline_layout_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;

			VkResult result = vkCreatePipelineLayout(m_logical_device, &pipeline_layout_create_info, nullptr, &m_pipeline_layout);
			
			if(result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create pipeline layout!!");
			}

			// dynamic rendering
			VkPipelineRenderingCreateInfo rendering_info{};
			rendering_info.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
			rendering_info.colorAttachmentCount = 1;
			rendering_info.pColorAttachmentFormats = &m_swapchain_format;

			// create pipeline
			VkGraphicsPipelineCreateInfo pipeline_create_info{};
			pipeline_create_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;

			pipeline_create_info.pNext = &rendering_info;

			pipeline_create_info.stageCount = 2;
			pipeline_create_info.pStages = shader_stages;

			pipeline_create_info.pVertexInputState = &vertex_input;
			pipeline_create_info.pInputAssemblyState = &input_assembly;
			pipeline_create_info.pViewportState = &viewport_state;
			pipeline_create_info.pRasterizationState = &rasterizer;
			pipeline_create_info.pMultisampleState = &multisampling;
			pipeline_create_info.pColorBlendState = &color_blending;

			pipeline_create_info.layout = m_pipeline_layout;
			pipeline_create_info.renderPass = VK_NULL_HANDLE;

			result = vkCreateGraphicsPipelines(
				m_logical_device,
				VK_NULL_HANDLE,
				1,
				&pipeline_create_info,
				nullptr,
				&m_graphics_pipeline
			);

			if(result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create graphics pipeline!");
			}

			vkDestroyShaderModule(
				m_logical_device, m_vertex_shader_module, nullptr
			);

			vkDestroyShaderModule(
				m_logical_device, m_frag_shader_module, nullptr
			);
		}
		void VulkanContext::create_command_pool()
		{
			VkCommandPoolCreateInfo command_pool_create_info{};
			command_pool_create_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
			command_pool_create_info.queueFamilyIndex = m_graphics_queue_family_index.value();
			command_pool_create_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

			VkResult result = vkCreateCommandPool(
				m_logical_device,
				&command_pool_create_info,
				nullptr,
				&m_command_pool
			);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create command pool!");

			}
		}

		void VulkanContext::create_command_buffer()
		{
			VkCommandBufferAllocateInfo allocate_info{};
			allocate_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
			allocate_info.commandPool = m_command_pool;
			allocate_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
			allocate_info.commandBufferCount = 1;

			VkResult result = vkAllocateCommandBuffers(
				m_logical_device,
				&allocate_info,
				&m_command_buffer
			);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to allocate command buffer!");
			}
		}
		void VulkanContext::create_synchronization()
		{
			VkSemaphoreCreateInfo semaphore_create_info{};
			semaphore_create_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

			VkFenceCreateInfo fence_create_info{};
			fence_create_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
			fence_create_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;

			VkResult result = vkCreateSemaphore(
				m_logical_device,
				&semaphore_create_info,
				nullptr,
				&m_image_available_semaphore
			);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create semaphore!");
			}

			m_render_finished_semaphores.resize(m_swapchain_images.size());

			for (auto& semaphore : m_render_finished_semaphores)
			{
				result = vkCreateSemaphore(
					m_logical_device,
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
				m_logical_device,
				&fence_create_info,
				nullptr,
				&m_in_flight_fence
			);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create fence!");
			}
		}

		void VulkanContext::record_command_buffer(uint32_t image_index)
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
			barrier.image = m_swapchain_images[image_index];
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
				m_swapchain_image_views[image_index];

			color_attachment.imageLayout =
				VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

			color_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
			color_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
			color_attachment.clearValue = clear_color;

			VkRenderingInfo rendering_info{};
			rendering_info.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;

			rendering_info.renderArea.offset = { 0, 0 };
			rendering_info.renderArea.extent = m_swapchain_extent;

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
				m_graphics_pipeline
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

		void VulkanContext::render()
		{
			vkWaitForFences(
				m_logical_device,
				1,
				&m_in_flight_fence,
				VK_TRUE,
				UINT64_MAX
			);

			uint32_t image_index;

			VkResult result = vkAcquireNextImageKHR(
				m_logical_device,
				m_swapchain,
				UINT64_MAX,
				m_image_available_semaphore,
				VK_NULL_HANDLE,
				&image_index
			);

			if (result == VK_ERROR_OUT_OF_DATE_KHR)
				return;

			if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
			{
				throw std::runtime_error("Failed to acquire image");
			}

			vkResetFences(
				m_logical_device,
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
				m_graphics_queue,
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
			present_info.pWaitSemaphores =
				&m_render_finished_semaphores[image_index];

			present_info.swapchainCount = 1;
			present_info.pSwapchains = &m_swapchain;
			present_info.pImageIndices = &image_index;

			result = vkQueuePresentKHR(m_graphics_queue, &present_info);

			if (result != VK_SUCCESS &&
				result != VK_SUBOPTIMAL_KHR &&
				result != VK_ERROR_OUT_OF_DATE_KHR)
			{
				throw std::runtime_error("Failed to present image");
			}
		}
	}

}

