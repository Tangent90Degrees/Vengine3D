//
// Created by Victor Liu on 12/5/26.
//

#ifndef VENGINE_SIMPLE_RENDER_SYSTEM_H
#define VENGINE_SIMPLE_RENDER_SYSTEM_H

#include "camera.h"
#include "device.h"
#include "game_object.h"
#include "pipeline.h"

namespace Vengine {
    class SimpleRenderSystem {
    public:
        SimpleRenderSystem(Device &device, VkRenderPass render_pass);
        ~SimpleRenderSystem();

        SimpleRenderSystem(const SimpleRenderSystem &)            = delete;
        SimpleRenderSystem &operator=(const SimpleRenderSystem &) = delete;

        void render_game_objects(
            VkCommandBuffer          command_buffer,
            const std::vector<GameObject> &game_objects,
            const Camera &           camera
        ) const;

    private:
        Device &device_;

        VkPipelineLayout          pipeline_layout_ = VK_NULL_HANDLE;
        std::unique_ptr<Pipeline> pipeline_;

        void create_pipeline(VkRenderPass render_pass);
        void create_pipeline_layout();
    };
} // Vengine

#endif //VENGINE_SIMPLE_RENDER_SYSTEM_H
