#include "pipeline.h"
#include "vulkan_context.h"
#include "swapchain.h"
#include <shader_loader.h>

#include <vector>

namespace vulkan_engine
{
	namespace vulkan
	{
		Pipeline::Pipeline(VulkanContext& _vulkan_context, Swapchain& _swapchain) 
			: vulkan_context(_vulkan_context), swapchain(_swapchain) {}
		
		Pipeline::~Pipeline()
		{
			cleanup();
		}

		void Pipeline::init()
		{
			create_pipeline();
		}

		void Pipeline::cleanup()
		{
			vkDestroyPipeline(vulkan_context.get_logical_device(), m_graphics_pipeline, nullptr);
			vkDestroyPipelineLayout(vulkan_context.get_logical_device(), m_pipeline_layout, nullptr);

			m_graphics_pipeline = VK_NULL_HANDLE;
			m_pipeline_layout = VK_NULL_HANDLE;
		}

		void Pipeline::create_pipeline()
		{
			// shader module for vertex shader
			std::vector<uint32_t> vert_shader = load_shader("vert.spv");
			VkShaderModuleCreateInfo vertex_shader_module_create_info{};
			vertex_shader_module_create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
			vertex_shader_module_create_info.codeSize = vert_shader.size() * sizeof(uint32_t);
			vertex_shader_module_create_info.pCode = vert_shader.data();

			vkCreateShaderModule(vulkan_context.get_logical_device(), &vertex_shader_module_create_info, nullptr, &m_vertex_shader_module);

			// shader module for fragment shader
			std::vector<uint32_t> frag_shader = load_shader("frag.spv");
			VkShaderModuleCreateInfo frag_shader_module_create_info{};
			frag_shader_module_create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
			frag_shader_module_create_info.codeSize = frag_shader.size() * sizeof(uint32_t);
			frag_shader_module_create_info.pCode = frag_shader.data();

			vkCreateShaderModule(vulkan_context.get_logical_device(), &frag_shader_module_create_info, nullptr, &m_frag_shader_module);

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
			viewport.width = static_cast<float>(swapchain.get_extent().width);
			viewport.height = static_cast<float>(swapchain.get_extent().height);
			viewport.minDepth = 0.0f;
			viewport.maxDepth = 1.0f;

			VkRect2D scissor{};
			scissor.offset = { 0, 0 };
			scissor.extent = swapchain.get_extent();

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

			VkResult result = vkCreatePipelineLayout(vulkan_context.get_logical_device(), &pipeline_layout_create_info, nullptr, &m_pipeline_layout);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create pipeline layout!!");
			}

			// dynamic rendering
			VkPipelineRenderingCreateInfo rendering_info{};
			rendering_info.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
			rendering_info.colorAttachmentCount = 1;

			VkFormat form_ = swapchain.get_format();
			rendering_info.pColorAttachmentFormats = &form_;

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

			// vertex binding
			VkVertexInputBindingDescription binding_descrp{};
			binding_descrp.binding = 0;
			binding_descrp.stride = sizeof(float) * 2; // vertex (x,y) element of floats
			binding_descrp.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

			VkVertexInputAttributeDescription attr_descrp{};
			attr_descrp.binding = 0;
			attr_descrp.location = 0;
			attr_descrp.format = VK_FORMAT_R32G32_SFLOAT;
			attr_descrp.offset = 0;

			VkPipelineVertexInputStateCreateInfo vertex_input_info{};
			vertex_input_info.sType =
				VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

			vertex_input_info.vertexBindingDescriptionCount = 1;
			vertex_input_info.pVertexBindingDescriptions =
				&binding_descrp;

			vertex_input_info.vertexAttributeDescriptionCount = 1;
			vertex_input_info.pVertexAttributeDescriptions =
				&attr_descrp;

			pipeline_create_info.pVertexInputState = &vertex_input_info;

			result = vkCreateGraphicsPipelines(
				vulkan_context.get_logical_device(),
				VK_NULL_HANDLE,
				1,
				&pipeline_create_info,
				nullptr,
				&m_graphics_pipeline
			);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create graphics pipeline!");
			}

			vkDestroyShaderModule(
				vulkan_context.get_logical_device(), m_vertex_shader_module, nullptr
			);

			vkDestroyShaderModule(
				vulkan_context.get_logical_device(), m_frag_shader_module, nullptr
			);

		}
	}
}


