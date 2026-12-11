/**
 * Vengine pipeline.h
 * Created by Victor Liu on 11/23/26.
 */

#ifndef VENGINE_PIPELINE_H
#define VENGINE_PIPELINE_H

#include <filesystem>
#include "device.h"

namespace Vengine {
    struct PipelineConfig {
        VkPipelineViewportStateCreateInfo      viewport_info;
        VkPipelineInputAssemblyStateCreateInfo input_assembly_info;
        VkPipelineRasterizationStateCreateInfo rasterization_info;
        VkPipelineMultisampleStateCreateInfo   multisample_info;
        VkPipelineColorBlendAttachmentState    color_blend_attachment;
        VkPipelineColorBlendStateCreateInfo    color_blend_info;
        VkPipelineDepthStencilStateCreateInfo  depth_stencil_info;
        std::vector<VkDynamicState>            dynamic_state_enables;
        VkPipelineDynamicStateCreateInfo       dynamic_state_info;

        VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
        VkRenderPass     render_pass     = VK_NULL_HANDLE;
        uint32_t         subpass         = 0;

        PipelineConfig();

        PipelineConfig(const PipelineConfig &)            = delete;
        PipelineConfig &operator=(const PipelineConfig &) = delete;
    };

    class Pipeline {
    public:
        Pipeline(
            Device &                     device,
            const std::filesystem::path &vert_path,
            const std::filesystem::path &frag_path,
            const PipelineConfig &       config
        );

        ~Pipeline();

        Pipeline(const Pipeline &)            = delete;
        Pipeline &operator=(const Pipeline &) = delete;

        void bind(VkCommandBuffer command_buffer) const;

    private:
        Device &device_;

        VkPipeline     gfx_pipeline_       = VK_NULL_HANDLE;
        VkShaderModule vert_shader_module_ = VK_NULL_HANDLE;
        VkShaderModule frag_shader_module_ = VK_NULL_HANDLE;

        static std::vector<char> read_file(const std::filesystem::path &path);

        void create_shader_module(const std::vector<char> &code, VkShaderModule *shader_module) const;
    };
}

#endif //VENGINE_PIPELINE_H
