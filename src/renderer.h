/**
 * Vengine renderer.h
 * Created by Victor Liu on 12/5/26.
 */

#ifndef VENGINE_RENDERER_H
#define VENGINE_RENDERER_H

#include <assert.h>

#include "device.h"
#include "pipeline.h"
#include "swap_chain.h"
#include "window.h"

namespace Vengine {
    class Renderer {
    public:
        Renderer(Window &window, Device &device);
        ~Renderer();

        Renderer(const Renderer &)            = delete;
        Renderer &operator=(const Renderer &) = delete;

        [[nodiscard]] VkRenderPass swap_chain_render_pass() const {
            return swap_chain_->render_pass();
        }

        [[nodiscard]] float aspect_ratio() const {
            return swap_chain_->extent_aspect_ratio();
        }

        [[nodiscard]] bool is_frame_in_progress() const { return is_frame_started_; }

        [[nodiscard]] VkCommandBuffer current_command_buffer() const {
            assert(is_frame_started_ && "Cannot get command buffer when frame not in progress");
            return command_buffers_[current_frame_index_];
        }

        [[nodiscard]] size_t frame_index() const {
            assert(is_frame_started_ && "Cannot get frame index when frame not in progress");
            return current_frame_index_;
        }

        VkCommandBuffer begin_frame();
        void            end_frame();

        void begin_swap_chain_render_pass(VkCommandBuffer command_buffer) const;
        void end_swap_chain_render_pass(VkCommandBuffer command_buffer) const;

    private:
        Window &window_;
        Device &device_;

        std::unique_ptr<SwapChain>   swap_chain_;
        std::vector<VkCommandBuffer> command_buffers_;

        uint32_t current_image_index_ = 0;
        size_t   current_frame_index_ = 0;
        bool     is_frame_started_    = false;

        void create_command_buffers();
        void free_command_buffers();
        void recreate_swap_chain();
    };
} // Vengine

#endif //VENGINE_RENDERER_H
