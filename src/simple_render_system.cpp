//
// Created by Victor Liu on 12/5/26.
//

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include "simple_render_system.h"

namespace Vengine {
    namespace {
        struct SimplePushConstantData {
            glm::mat4 transform { 1.F };
            alignas(16)
            glm::vec3 color;
        };
    }

    SimpleRenderSystem::SimpleRenderSystem(Device &device, const VkRenderPass render_pass)
        : device_(device) {
        create_pipeline_layout();
        create_pipeline(render_pass);
    }


    SimpleRenderSystem::~SimpleRenderSystem() {
        vkDestroyPipelineLayout(device_.device(), pipeline_layout_, nullptr);
    }

    void SimpleRenderSystem::render_game_objects(
        const VkCommandBuffer    command_buffer,
        std::vector<GameObject> &game_objects,
        const Camera &           camera
    ) const {
        pipeline_->bind(command_buffer);

        const auto projection_view = camera.projection_mat() * camera.view_mat();

        for (auto &obj : game_objects) {
            obj.transform.rotation.y =
                glm::mod(obj.transform.rotation.y + 0.01F, glm::two_pi<float>());
            obj.transform.rotation.x =
                glm::mod(obj.transform.rotation.x + 0.005F, glm::two_pi<float>());

            SimplePushConstantData push {
                .transform = projection_view * obj.transform.mat(),
                .color     = obj.color
            };

            vkCmdPushConstants(
                command_buffer,
                pipeline_layout_,
                VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                0,
                sizeof(SimplePushConstantData),
                &push
            );
            obj.model->bind(command_buffer);
            obj.model->draw(command_buffer);
        }
    }


    void SimpleRenderSystem::create_pipeline(const VkRenderPass render_pass) {
        assert(pipeline_layout_ && "Cannot create pipeline before pipeline layout");

        PipelineConfig pipeline_config;
        pipeline_config.pipeline_layout = pipeline_layout_;
        pipeline_config.render_pass     = render_pass;

        pipeline_ = std::make_unique<Pipeline>(
            device_,
            std::filesystem::path(SHADER_DIR) / "simple.vert.spv",
            std::filesystem::path(SHADER_DIR) / "simple.frag.spv",
            pipeline_config
        );
    }


    void SimpleRenderSystem::create_pipeline_layout() {
        VkPushConstantRange push_constant_range {
            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            .offset     = 0,
            .size       = sizeof(SimplePushConstantData)
        };

        const VkPipelineLayoutCreateInfo layout_info {
            .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
            .pNext                  = nullptr,
            .flags                  = 0,
            .setLayoutCount         = 0,
            .pSetLayouts            = nullptr,
            .pushConstantRangeCount = 1,
            .pPushConstantRanges    = &push_constant_range
        };

        if (
            vkCreatePipelineLayout(
                device_.device(), &layout_info, nullptr, &pipeline_layout_
            ) != VK_SUCCESS
        ) {
            throw std::runtime_error("Failed to create pipeline layout");
        }
    }
} // Vengine
