#pragma once

#include <vector>
#include <vulkan/vulkan.h>
#include "device.h"

namespace Vengine {
    class SwapChain {
    public:
        static constexpr int MAX_FRAMES_IN_FLIGHT = 2;

        SwapChain(Device &device_ref, VkExtent2D extent);
        SwapChain(Device &device_ref, VkExtent2D extent, const std::shared_ptr<SwapChain> &previous);
        ~SwapChain();

        SwapChain(const SwapChain &)            = delete;
        SwapChain &operator=(const SwapChain &) = delete;

        [[nodiscard]] VkFramebuffer frame_buffer(const size_t index) const {
            return swap_chain_framebuffers_[index];
        }

        [[nodiscard]] VkRenderPass render_pass() const {
            return render_pass_;
        }

        [[nodiscard]] VkImageView image_view(const size_t index) const {
            return swap_chain_image_views_[index];
        }

        [[nodiscard]] size_t     image_count() const { return swap_chain_images_.size(); }
        [[nodiscard]] VkFormat   swap_chain_image_format() const { return swap_chain_image_format_; }
        [[nodiscard]] VkExtent2D swap_chain_extent() const { return swap_chain_extent_; }
        [[nodiscard]] uint32_t   width() const { return swap_chain_extent_.width; }
        [[nodiscard]] uint32_t   height() const { return swap_chain_extent_.height; }

        [[nodiscard]] float extent_aspect_ratio() const {
            return static_cast<float>(swap_chain_extent_.width) /
                   static_cast<float>(swap_chain_extent_.height);
        }

        [[nodiscard]] VkFormat find_depth_format() const;

        VkResult acquire_next_image(uint32_t *image_index) const;
        VkResult submit_command_buffers(const VkCommandBuffer *buffers, const uint32_t *image_index);

        [[nodiscard]] bool same_swap_format_as(const SwapChain &other) const {
            return swap_chain_image_format_ == other.swap_chain_image_format_ &&
                   swap_chain_depth_format_ == other.swap_chain_depth_format_;
        }

    private:
        void init();
        void create_swap_chain();
        void create_image_views();
        void create_depth_resources();
        void create_render_pass();
        void create_framebuffers();
        void create_sync_objects();

        static VkSurfaceFormatKHR choose_swap_surface_format(
            const std::vector<VkSurfaceFormatKHR> &available_formats
        );

        static VkPresentModeKHR choose_swap_present_mode(
            const std::vector<VkPresentModeKHR> &available_present_modes
        );

        [[nodiscard]] VkExtent2D choose_swap_extent(const VkSurfaceCapabilitiesKHR &capabilities) const;

        VkFormat   swap_chain_image_format_ = {};
        VkFormat   swap_chain_depth_format_ = {};
        VkExtent2D swap_chain_extent_       = {};

        std::vector<VkFramebuffer> swap_chain_framebuffers_;
        VkRenderPass               render_pass_ {};

        std::vector<VkImage>        depth_images_;
        std::vector<VkDeviceMemory> depth_image_memories_;
        std::vector<VkImageView>    depth_image_views_;
        std::vector<VkImage>        swap_chain_images_;
        std::vector<VkImageView>    swap_chain_image_views_;

        Device &                   device_;
        VkExtent2D                 window_extent_;
        VkSwapchainKHR             swap_chain_ = VK_NULL_HANDLE;
        std::shared_ptr<SwapChain> old_swap_chain_;

        std::vector<VkSemaphore> image_available_semaphores_;
        std::vector<VkSemaphore> render_finished_semaphores_;
        std::vector<VkFence>     in_flight_fences_;
        std::vector<VkFence>     images_in_flight_;
        size_t                   current_frame_ = 0;
    };
} // namespace Vengine
