/**
 * Vengine renderer.cpp
 * Created by Victor Liu on 12/5/26.
 */

#include "renderer.h"

namespace Vengine {
    Renderer::Renderer(Window &window, Device &device)
        : window_(window), device_(device) {
        recreate_swap_chain();
        create_command_buffers();
    }


    Renderer::~Renderer() {
        free_command_buffers();
    }

    VkCommandBuffer Renderer::begin_frame() {
        assert(!is_frame_started_ && "Cannot begin frame while already in progress");

        const auto res = swap_chain_->acquire_next_image(&current_image_index_);
        if (res == VK_ERROR_OUT_OF_DATE_KHR) {
            recreate_swap_chain();
            return VK_NULL_HANDLE;
        }

        if (res != VK_SUCCESS && res != VK_SUBOPTIMAL_KHR) {
            throw std::runtime_error("Failed to acquire framebuffer image");
        }

        is_frame_started_         = true;
        const auto command_buffer = current_command_buffer();

        constexpr VkCommandBufferBeginInfo begin_info {
            .sType            = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .pNext            = nullptr,
            .flags            = 0,
            .pInheritanceInfo = nullptr
        };
        if (vkBeginCommandBuffer(command_buffer, &begin_info) != VK_SUCCESS) {
            throw std::runtime_error("Failed to begin recording command buffer");
        }

        return command_buffer;
    }


    void Renderer::end_frame() {
        assert(is_frame_started_ && "Cannot end frame while frame is not in progress");
        const auto command_buffer = current_command_buffer();
        if (vkEndCommandBuffer(command_buffer) != VK_SUCCESS) {
            throw std::runtime_error("Failed to record command buffer");
        }

        if (
            const auto res =
                swap_chain_->submit_command_buffers(&command_buffer, &current_image_index_);
            res == VK_ERROR_OUT_OF_DATE_KHR || res == VK_SUBOPTIMAL_KHR || window_.was_resized()
        ) {
            window_.reset_window_resized_flag();
            recreate_swap_chain();
        } else if (res != VK_SUCCESS) {
            throw std::runtime_error("Failed to submit command buffer");
        }

        is_frame_started_    = false;
        current_frame_index_ = (current_frame_index_ + 1) % SwapChain::MAX_FRAMES_IN_FLIGHT;
    }


    void Renderer::begin_swap_chain_render_pass(const VkCommandBuffer command_buffer) const {
        assert(is_frame_started_ && "Cannot begin frame if frame is not in progress");
        assert(
            command_buffer == current_command_buffer() &&
            "Cannot begin render pass on a command buffer from a different frame"
        );

        std::array<VkClearValue, 2> clear_values {};
        clear_values[0].color        = { { 0.01F, 0.01F, 0.01F, 1.0F } };
        clear_values[1].depthStencil = { .depth = 1.0F, .stencil = 0 };

        const VkRenderPassBeginInfo render_pass_begin_info {
            .sType       = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
            .pNext       = nullptr,
            .renderPass  = swap_chain_->render_pass(),
            .framebuffer = swap_chain_->frame_buffer(current_image_index_),
            .renderArea {
                .offset { .x = 0, .y = 0 },
                .extent = swap_chain_->swap_chain_extent()
            },
            .clearValueCount = static_cast<uint32_t>(clear_values.size()),
            .pClearValues    = clear_values.data()
        };

        vkCmdBeginRenderPass(
            command_buffer, &render_pass_begin_info, VK_SUBPASS_CONTENTS_INLINE
        );

        const VkViewport viewport {
            .x        = 0.0F,
            .y        = 0.0F,
            .width    = static_cast<float>(swap_chain_->swap_chain_extent().width),
            .height   = static_cast<float>(swap_chain_->swap_chain_extent().height),
            .minDepth = 0.0F,
            .maxDepth = 1.0F
        };
        const VkRect2D scissor {
            .offset { .x = 0, .y = 0 },
            .extent = swap_chain_->swap_chain_extent()
        };
        vkCmdSetViewport(command_buffer, 0, 1, &viewport);
        vkCmdSetScissor(command_buffer, 0, 1, &scissor);
    }


    void Renderer::end_swap_chain_render_pass(const VkCommandBuffer command_buffer) const {
        assert(is_frame_started_ && "Cannot end frame if frame is not in progress");
        assert(
            command_buffer == current_command_buffer() &&
            "Cannot end render pass on a command buffer from a different frame"
        );
        vkCmdEndRenderPass(command_buffer);
    }


    void Renderer::create_command_buffers() {
        command_buffers_.resize(SwapChain::MAX_FRAMES_IN_FLIGHT);

        const VkCommandBufferAllocateInfo alloc_info {
            .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .pNext              = nullptr,
            .commandPool        = device_.command_pool(),
            .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = static_cast<uint32_t>(command_buffers_.size())
        };

        if (
            vkAllocateCommandBuffers(
                device_.device(), &alloc_info, command_buffers_.data()
            ) != VK_SUCCESS
        ) {
            throw std::runtime_error("Failed to allocate command buffers");
        }
    }


    void Renderer::free_command_buffers() {
        vkFreeCommandBuffers(
            device_.device(),
            device_.command_pool(),
            static_cast<uint32_t>(command_buffers_.size()),
            command_buffers_.data()
        );
        command_buffers_.clear();
    }


    void Renderer::recreate_swap_chain() {
        auto extent = window_.extent();
        while (extent.width == 0 || extent.height == 0) {
            extent = window_.extent();
            glfwWaitEvents();
        }
        vkDeviceWaitIdle(device_.device());

        if (swap_chain_ == nullptr) {
            swap_chain_ = std::make_unique<SwapChain>(device_, extent);
        } else {
            std::shared_ptr old_swap_chain = std::move(swap_chain_);
            swap_chain_                    = std::make_unique<SwapChain>(device_, extent, old_swap_chain);

            if (!old_swap_chain->same_swap_format_as(*swap_chain_)) {
                throw std::runtime_error("Swap chain image(or depth) format has changed");
            }
        }

        // come back to this later on
    }
} // Vengine
