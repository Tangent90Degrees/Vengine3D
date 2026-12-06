#include "swap_chain.h"

#include <array>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>

namespace Vengine {
    SwapChain::SwapChain(Device &device_ref, const VkExtent2D extent)
        : device_(device_ref), window_extent_(extent) {
        init();
    }


    SwapChain::SwapChain(
        Device &                          device_ref,
        const VkExtent2D                  extent,
        const std::shared_ptr<SwapChain> &previous
    )
        : device_(device_ref),
          window_extent_(extent),
          old_swap_chain_(previous) {
        init();

        // Clean up old swap chain since it is no longer needed
        old_swap_chain_ = nullptr;
    }


    SwapChain::~SwapChain() {
        for (const auto image_view : swap_chain_image_views_) {
            vkDestroyImageView(device_.device(), image_view, nullptr);
        }
        swap_chain_image_views_.clear();

        if (swap_chain_) {
            vkDestroySwapchainKHR(device_.device(), swap_chain_, nullptr);
            swap_chain_ = nullptr;
        }

        for (size_t i = 0; i < depth_images_.size(); i++) {
            vkDestroyImageView(device_.device(), depth_image_views_[i], nullptr);
            vkDestroyImage(device_.device(), depth_images_[i], nullptr);
            vkFreeMemory(device_.device(), depth_image_memories_[i], nullptr);
        }

        for (const auto framebuffer : swap_chain_framebuffers_) {
            vkDestroyFramebuffer(device_.device(), framebuffer, nullptr);
        }

        vkDestroyRenderPass(device_.device(), render_pass_, nullptr);

        // Cleanup synchronization objects
        for (const auto sem : render_finished_semaphores_) {
            vkDestroySemaphore(device_.device(), sem, nullptr);
        }
        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            vkDestroySemaphore(device_.device(), image_available_semaphores_[i], nullptr);
            vkDestroyFence(device_.device(), in_flight_fences_[i], nullptr);
        }
    }

    VkResult SwapChain::acquire_next_image(uint32_t *image_index) const {
        vkWaitForFences(
            device_.device(),
            1,
            &in_flight_fences_[current_frame_],
            VK_TRUE,
            std::numeric_limits<uint64_t>::max()
        );

        const VkResult result = vkAcquireNextImageKHR(
            device_.device(),
            swap_chain_,
            std::numeric_limits<uint64_t>::max(),
            image_available_semaphores_[current_frame_], // must be a not signaled semaphore
            VK_NULL_HANDLE,
            image_index
        );

        return result;
    }

    VkResult SwapChain::submit_command_buffers(
        const VkCommandBuffer *buffers, const uint32_t *image_index
    ) {
        if (images_in_flight_[*image_index]) {
            vkWaitForFences(
                device_.device(),
                1,
                &images_in_flight_[*image_index],
                VK_TRUE,
                UINT64_MAX
            );
        }
        images_in_flight_[*image_index] = in_flight_fences_[current_frame_];


        const VkSemaphore wait_semaphores[] {
            image_available_semaphores_[current_frame_]
        };

        constexpr VkPipelineStageFlags wait_stages[] {
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
        };

        /**
         * One render-finished semaphore per swap chain image: presentation holds
         * this semaphore until the image is displayed and re-acquired, so it
         * must never be reused for a different image while in flight.
         */
        const VkSemaphore signal_semaphores[] = { render_finished_semaphores_[*image_index] };

        const VkSubmitInfo submit_info {
            .sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO,
            .pNext                = nullptr,
            .waitSemaphoreCount   = 1,
            .pWaitSemaphores      = wait_semaphores,
            .pWaitDstStageMask    = wait_stages,
            .commandBufferCount   = 1,
            .pCommandBuffers      = buffers,
            .signalSemaphoreCount = 1,
            .pSignalSemaphores    = signal_semaphores
        };

        vkResetFences(device_.device(), 1, &in_flight_fences_[current_frame_]);
        if (
            vkQueueSubmit(
                device_.graphics_queue(), 1, &submit_info, in_flight_fences_[current_frame_]
            ) != VK_SUCCESS
        ) {
            throw std::runtime_error("Failed to submit draw command buffer");
        }

        const VkSwapchainKHR swap_chains[] = { swap_chain_ };

        const VkPresentInfoKHR present_info {
            .sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .pNext              = nullptr,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores    = signal_semaphores,
            .swapchainCount     = 1,
            .pSwapchains        = swap_chains,
            .pImageIndices      = image_index,
            .pResults           = nullptr
        };

        const auto result = vkQueuePresentKHR(device_.present_queue(), &present_info);

        current_frame_ = (current_frame_ + 1) % MAX_FRAMES_IN_FLIGHT;

        return result;
    }


    void SwapChain::init() {
        create_swap_chain();
        create_image_views();
        create_render_pass();
        create_depth_resources();
        create_framebuffers();
        create_sync_objects();
    }


    void SwapChain::create_swap_chain() {
        auto [
            capabilities,
            formats,
            present_modes
        ] = device_.swap_chain_support();

        auto [surface_format, surface_colorspace]
            = choose_swap_surface_format(formats);

        const VkPresentModeKHR present_mode = choose_swap_present_mode(present_modes);
        const VkExtent2D       extent       = choose_swap_extent(capabilities);

        uint32_t img_count = capabilities.minImageCount + 1;
        if (capabilities.maxImageCount > 0 && img_count > capabilities.maxImageCount) {
            img_count = capabilities.maxImageCount;
        }

        const QueueFamilyIndices indices = device_.find_physical_queue_families();

        const uint32_t queue_family_indices[] { indices.graphics_family, indices.present_family };

        VkSwapchainCreateInfoKHR create_info {
            .sType                 = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
            .pNext                 = nullptr,
            .flags                 = 0,
            .surface               = device_.surface(),
            .minImageCount         = img_count,
            .imageFormat           = surface_format,
            .imageColorSpace       = surface_colorspace,
            .imageExtent           = extent,
            .imageArrayLayers      = 1,
            .imageUsage            = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
            .imageSharingMode      = VK_SHARING_MODE_EXCLUSIVE,
            .queueFamilyIndexCount = 0,
            .pQueueFamilyIndices   = nullptr,
            .preTransform          = capabilities.currentTransform,
            .compositeAlpha        = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
            .presentMode           = present_mode,
            .clipped               = VK_TRUE,
            .oldSwapchain          = old_swap_chain_ ? old_swap_chain_->swap_chain_ : VK_NULL_HANDLE
        };

        if (indices.graphics_family != indices.present_family) {
            create_info.imageSharingMode      = VK_SHARING_MODE_CONCURRENT;
            create_info.queueFamilyIndexCount = 2;
            create_info.pQueueFamilyIndices   = queue_family_indices;
        }

        if (vkCreateSwapchainKHR(device_.device(), &create_info, nullptr, &swap_chain_)
            != VK_SUCCESS) {
            throw std::runtime_error("Failed to create swap chain");
        }

        // we only specified a minimum number of images in the swap chain, so the implementation is
        // allowed to create a swap chain with more. That's why we'll first query the final number of
        // images with `vkGetSwapchainImagesKHR`, then resize the container and finally call it again to
        // retrieve the handles.
        vkGetSwapchainImagesKHR(
            device_.device(), swap_chain_, &img_count, nullptr
        );
        swap_chain_images_.resize(img_count);
        vkGetSwapchainImagesKHR(
            device_.device(), swap_chain_, &img_count, swap_chain_images_.data()
        );

        swap_chain_image_format_ = surface_format;
        swap_chain_extent_       = extent;
    }

    void SwapChain::create_image_views() {
        swap_chain_image_views_.resize(swap_chain_images_.size());
        for (size_t i = 0; i < swap_chain_images_.size(); i++) {
            VkImageViewCreateInfo viewInfo {
                .sType      = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .pNext      = nullptr,
                .flags      = 0,
                .image      = swap_chain_images_[i],
                .viewType   = VK_IMAGE_VIEW_TYPE_2D,
                .format     = swap_chain_image_format_,
                .components = {},
                .subresourceRange {
                    .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                    .baseMipLevel   = 0,
                    .levelCount     = 1,
                    .baseArrayLayer = 0,
                    .layerCount     = 1
                }
            };

            if (vkCreateImageView(device_.device(), &viewInfo, nullptr, &swap_chain_image_views_[i]) !=
                VK_SUCCESS) {
                throw std::runtime_error("failed to create texture image view!");
            }
        }
    }

    void SwapChain::create_render_pass() {
        const VkAttachmentDescription depth_attachment {
            .flags          = 0,
            .format         = find_depth_format(),
            .samples        = VK_SAMPLE_COUNT_1_BIT,
            .loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp        = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
            .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED,
            .finalLayout    = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        };

        constexpr VkAttachmentReference depth_attachment_ref {
            .attachment = 1,
            .layout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
        };

        const VkAttachmentDescription color_attachment {
            .flags          = 0,
            .format         = swap_chain_image_format(),
            .samples        = VK_SAMPLE_COUNT_1_BIT,
            .loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp        = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
            .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED,
            .finalLayout    = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        };

        constexpr VkAttachmentReference color_attachment_ref {
            .attachment = 0,
            .layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
        };

        const VkSubpassDescription subpass {
            .flags                   = 0,
            .pipelineBindPoint       = VK_PIPELINE_BIND_POINT_GRAPHICS,
            .inputAttachmentCount    = 0,
            .pInputAttachments       = nullptr,
            .colorAttachmentCount    = 1,
            .pColorAttachments       = &color_attachment_ref,
            .pResolveAttachments     = nullptr,
            .pDepthStencilAttachment = &depth_attachment_ref,
            .preserveAttachmentCount = 0,
            .pPreserveAttachments    = nullptr
        };

        constexpr VkSubpassDependency dependency {
            .srcSubpass   = VK_SUBPASS_EXTERNAL,
            .dstSubpass   = 0,
            .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
            .dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
            .srcAccessMask = 0,
            .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
            .dependencyFlags = 0
        };

        const std::array attachments = { color_attachment, depth_attachment };

        const VkRenderPassCreateInfo render_pass_info {
            .sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
            .pNext           = nullptr,
            .flags           = 0,
            .attachmentCount = static_cast<uint32_t>(attachments.size()),
            .pAttachments    = attachments.data(),
            .subpassCount    = 1,
            .pSubpasses      = &subpass,
            .dependencyCount = 1,
            .pDependencies   = &dependency
        };

        if (vkCreateRenderPass(device_.device(), &render_pass_info, nullptr, &render_pass_)
            != VK_SUCCESS) {
            throw std::runtime_error("failed to create render pass!");
        }
    }

    void SwapChain::create_framebuffers() {
        swap_chain_framebuffers_.resize(image_count());
        for (size_t i = 0; i < image_count(); i++) {
            std::array attachments {
                swap_chain_image_views_[i], depth_image_views_[i]
            };
            auto [width, height] = swap_chain_extent();

            VkFramebufferCreateInfo framebuffer_info {
                .sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
                .pNext           = nullptr,
                .flags           = 0,
                .renderPass      = render_pass_,
                .attachmentCount = static_cast<uint32_t>(attachments.size()),
                .pAttachments    = attachments.data(),
                .width           = width,
                .height          = height,
                .layers          = 1
            };

            if (
                vkCreateFramebuffer(
                    device_.device(),
                    &framebuffer_info,
                    nullptr,
                    &swap_chain_framebuffers_[i]
                ) != VK_SUCCESS
            ) {
                throw std::runtime_error("Failed to create framebuffer");
            }
        }
    }

    void SwapChain::create_depth_resources() {
        const VkFormat depth_format = find_depth_format();

        swap_chain_depth_format_ = depth_format;

        auto [width, height] = swap_chain_extent();

        depth_images_.resize(image_count());
        depth_image_memories_.resize(image_count());
        depth_image_views_.resize(image_count());

        for (size_t i = 0; i < depth_images_.size(); i++) {
            VkImageCreateInfo img_info {
                .sType                 = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
                .pNext                 = nullptr,
                .flags                 = 0,
                .imageType             = VK_IMAGE_TYPE_2D,
                .format                = depth_format,
                .extent                = { .width = width, .height = height, .depth = 1 },
                .mipLevels             = 1,
                .arrayLayers           = 1,
                .samples               = VK_SAMPLE_COUNT_1_BIT,
                .tiling                = VK_IMAGE_TILING_OPTIMAL,
                .usage                 = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                .sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
                .queueFamilyIndexCount = 0,
                .pQueueFamilyIndices   = nullptr,
                .initialLayout         = VK_IMAGE_LAYOUT_UNDEFINED
            };

            device_.create_image_with_info(
                img_info,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                depth_images_[i],
                depth_image_memories_[i]
            );

            VkImageViewCreateInfo viewInfo {
                .sType      = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .pNext      = nullptr,
                .flags      = 0,
                .image      = depth_images_[i],
                .viewType   = VK_IMAGE_VIEW_TYPE_2D,
                .format     = depth_format,
                .components = {},
                .subresourceRange {
                    .aspectMask     = VK_IMAGE_ASPECT_DEPTH_BIT,
                    .baseMipLevel   = 0,
                    .levelCount     = 1,
                    .baseArrayLayer = 0,
                    .layerCount     = 1
                }
            };

            if (vkCreateImageView(device_.device(), &viewInfo, nullptr, &depth_image_views_[i])
                != VK_SUCCESS) {
                throw std::runtime_error("Failed to create texture image view");
            }
        }
    }

    void SwapChain::create_sync_objects() {
        image_available_semaphores_.resize(MAX_FRAMES_IN_FLIGHT);
        render_finished_semaphores_.resize(image_count()); // one per swap chain image
        in_flight_fences_.resize(MAX_FRAMES_IN_FLIGHT);
        images_in_flight_.resize(image_count(), VK_NULL_HANDLE);

        constexpr VkSemaphoreCreateInfo semaphore_info {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0
        };

        constexpr VkFenceCreateInfo fence_info {
            .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
            .pNext = nullptr,
            .flags = VK_FENCE_CREATE_SIGNALED_BIT
        };

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            if (
                vkCreateSemaphore(
                    device_.device(), &semaphore_info, nullptr, &image_available_semaphores_[i]
                ) != VK_SUCCESS ||
                vkCreateFence(
                    device_.device(), &fence_info, nullptr, &in_flight_fences_[i]
                ) != VK_SUCCESS
            ) {
                throw std::runtime_error("Failed to create synchronization objects for a frame");
            }
        }

        for (size_t i = 0; i < image_count(); i++) {
            if (
                vkCreateSemaphore(
                    device_.device(), &semaphore_info, nullptr, &render_finished_semaphores_[i]
                ) != VK_SUCCESS
            ) {
                throw std::runtime_error("Failed to create synchronization objects for a frame");
            }
        }
    }

    VkSurfaceFormatKHR SwapChain::choose_swap_surface_format(
        const std::vector<VkSurfaceFormatKHR> &available_formats
    ) {
        for (const auto &available_format : available_formats) {
            if (
                available_format.format == VK_FORMAT_B8G8R8A8_SRGB &&
                available_format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR
            ) {
                return available_format;
            }
        }
        return available_formats[0];
    }

    VkPresentModeKHR SwapChain::choose_swap_present_mode(
        const std::vector<VkPresentModeKHR> &available_present_modes
    ) {
        for (const auto &available_present_mode : available_present_modes) {
            if (available_present_mode == VK_PRESENT_MODE_MAILBOX_KHR) {
                std::cout << "Present mode: Mailbox" << std::endl;
                return available_present_mode;
            }
        }

        // for (const auto &available_present_mode : available_present_modes) {
        //     if (available_present_mode == VK_PRESENT_MODE_IMMEDIATE_KHR) {
        //         std::cout << "Present mode: Immediate" << std::endl;
        //         return available_present_mode;
        //     }
        // }

        std::cout << "Present mode: V-Sync" << std::endl;
        return VK_PRESENT_MODE_FIFO_KHR;
    }

    VkExtent2D SwapChain::choose_swap_extent(const VkSurfaceCapabilitiesKHR &capabilities) const {
        if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
            return capabilities.currentExtent;
        }

        VkExtent2D actual_extent = window_extent_;

        actual_extent.width = std::max(
            capabilities.minImageExtent.width,
            std::min(capabilities.maxImageExtent.width, actual_extent.width)
        );
        actual_extent.height = std::max(
            capabilities.minImageExtent.height,
            std::min(capabilities.maxImageExtent.height, actual_extent.height)
        );

        return actual_extent;
    }

    VkFormat SwapChain::find_depth_format() const {
        return device_.find_supported_format(
            {
                VK_FORMAT_D32_SFLOAT,
                VK_FORMAT_D32_SFLOAT_S8_UINT,
                VK_FORMAT_D24_UNORM_S8_UINT
            },
            VK_IMAGE_TILING_OPTIMAL,
            VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT
        );
    }
} // namespace Vengine
