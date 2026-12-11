/**
 * Vengine device.h
 * Created by Victor Liu on 11/23/26.
 */

#ifndef VENGINE_DEVICE_H
#define VENGINE_DEVICE_H

#include <vector>
#include "window.h"

namespace Vengine {
    struct SwapChainSupportDetails {
        VkSurfaceCapabilitiesKHR        capabilities;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR>   present_modes;
    };

    struct QueueFamilyIndices {
        uint32_t graphics_family           = 0;
        uint32_t present_family            = 0;
        bool     graphics_family_has_value = false;
        bool     present_family_has_value  = false;

        [[nodiscard]] bool is_complete() const {
            return graphics_family_has_value && present_family_has_value;
        }
    };

    class Device {
    public:
#ifdef NDEBUG
        const bool enable_validation_layers = false;
#else
        const bool enable_validation_layers = true;
#endif

        explicit Device(Window &window);
        ~Device();

        Device(const Device &)            = delete;
        Device(Device &&)                 = delete;
        Device &operator=(const Device &) = delete;
        Device &operator=(Device &&)      = delete;

        [[nodiscard]] VkCommandPool command_pool() const { return command_pool_; }
        [[nodiscard]] VkDevice      device() const { return device_; }
        [[nodiscard]] VkSurfaceKHR  surface() const { return surface_; }
        [[nodiscard]] VkQueue       graphics_queue() const { return graphics_queue_; }
        [[nodiscard]] VkQueue       present_queue() const { return present_queue_; }

        [[nodiscard]] SwapChainSupportDetails swap_chain_support() const {
            return query_swap_chain_support(physical_device_);
        }

        [[nodiscard]] uint32_t find_memory_type(
            uint32_t              type_filter,
            VkMemoryPropertyFlags property_flags
        ) const;

        [[nodiscard]] QueueFamilyIndices find_physical_queue_families() const {
            return find_queue_families(physical_device_);
        }

        [[nodiscard]] VkFormat find_supported_format(
            const std::vector<VkFormat> &candidates,
            VkImageTiling                tiling,
            VkFormatFeatureFlags         features
        ) const;

        // Buffer Helper Functions
        void create_buffer(
            VkDeviceSize          size,
            VkBufferUsageFlags    usage,
            VkMemoryPropertyFlags property_flags,
            VkBuffer &            buffer,
            VkDeviceMemory &      buffer_memory
        ) const;

        [[nodiscard]] VkCommandBuffer begin_single_time_commands() const;

        void end_single_time_commands(VkCommandBuffer command_buffer) const;
        void copy_buffer(VkBuffer src, VkBuffer dst, VkDeviceSize size) const;

        void copy_buffer_to_image(
            VkBuffer buffer,
            VkImage  image,
            uint32_t width,
            uint32_t height,
            uint32_t layer_count
        ) const;

        void create_image_with_info(
            const VkImageCreateInfo &image_info,
            VkMemoryPropertyFlags    property_flags,
            VkImage &                image,
            VkDeviceMemory &         image_memory
        ) const;

        VkPhysicalDeviceProperties properties {};

    private:
        void create_instance();
        void setup_debug_messenger();
        void create_surface();
        void pick_physical_device();
        void create_logical_device();
        void create_command_pool();

        bool is_device_suitable(VkPhysicalDevice device) const;

        [[nodiscard]] std::vector<const char *> required_extensions() const;

        [[nodiscard]] bool check_validation_layer_support() const;
        QueueFamilyIndices find_queue_families(VkPhysicalDevice device) const;

        static VkDebugUtilsMessengerCreateInfoEXT populate_debug_messenger_create_info();

        void                    has_GLFW_required_instance_extensions() const;
        bool                    check_device_extension_support(VkPhysicalDevice device) const;
        SwapChainSupportDetails query_swap_chain_support(VkPhysicalDevice device) const;

        VkInstance               instance_        = VK_NULL_HANDLE;
        VkDebugUtilsMessengerEXT debug_messenger_ = VK_NULL_HANDLE;
        VkPhysicalDevice         physical_device_ = VK_NULL_HANDLE;
        VkCommandPool            command_pool_    = VK_NULL_HANDLE;
        Window &                 window_;

        VkDevice     device_         = VK_NULL_HANDLE;
        VkSurfaceKHR surface_        = VK_NULL_HANDLE;
        VkQueue      graphics_queue_ = VK_NULL_HANDLE;
        VkQueue      present_queue_  = VK_NULL_HANDLE;

        const std::vector<const char *> validation_layers_ = { "VK_LAYER_KHRONOS_validation" };
        const std::vector<const char *> device_extensions_ = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    };
}

#endif // VENGINE_DEVICE_H
