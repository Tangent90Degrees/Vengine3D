#include "device.h"

#include <iostream>
#include <ranges>
#include <set>
#include <unordered_set>

namespace Vengine {
    static VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(
        [[maybe_unused]] VkDebugUtilsMessageSeverityFlagBitsEXT message_severity,
        [[maybe_unused]] VkDebugUtilsMessageTypeFlagsEXT        message_type,
        const VkDebugUtilsMessengerCallbackDataEXT *            callback_data,
        [[maybe_unused]] void *                                 user_data
    ) {
        std::cerr << "validation layer: " << callback_data->pMessage << std::endl;

        return VK_FALSE;
    }

    static void destroy_debug_utils_messenger_ext(
        const VkInstance               instance,
        const VkDebugUtilsMessengerEXT debug_messenger,
        const VkAllocationCallbacks *  allocator
    ) {
        const auto func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT")
        );
        if (func) func(instance, debug_messenger, allocator);
    }

    // class member functions
    Device::Device(Window &window) : window_(window) {
        create_instance();
        setup_debug_messenger();
        create_surface();
        pick_physical_device();
        create_logical_device();
        create_command_pool();
    }

    Device::~Device() {
        vkDestroyCommandPool(device_, command_pool_, nullptr);
        vkDestroyDevice(device_, nullptr);

        if (enable_validation_layers) {
            destroy_debug_utils_messenger_ext(instance_, debug_messenger_, nullptr);
        }

        vkDestroySurfaceKHR(instance_, surface_, nullptr);
        vkDestroyInstance(instance_, nullptr);
    }

    void Device::create_instance() {
        if (enable_validation_layers && !check_validation_layer_support()) {
            throw std::runtime_error("Validation layers requested, but not available");
        }

        constexpr VkApplicationInfo app_info {
            .sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO,
            .pNext              = nullptr,
            .pApplicationName   = "Vengine App",
            .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
            .pEngineName        = "Vengine",
            .engineVersion      = VK_MAKE_VERSION(1, 0, 0),
            .apiVersion         = VK_API_VERSION_1_0
        };

        const auto extensions = required_extensions();

        VkInstanceCreateInfo create_info {
            .sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            .pNext                   = nullptr,
            .flags                   = 0,
            .pApplicationInfo        = &app_info,
            .enabledLayerCount       = 0,
            .ppEnabledLayerNames     = nullptr,
            .enabledExtensionCount   = static_cast<uint32_t>(extensions.size()),
            .ppEnabledExtensionNames = extensions.data()
        };

        VkDebugUtilsMessengerCreateInfoEXT debug_create_info;
        if (enable_validation_layers) {
            create_info.enabledLayerCount   = static_cast<uint32_t>(validation_layers_.size());
            create_info.ppEnabledLayerNames = validation_layers_.data();
            debug_create_info               = populate_debug_messenger_create_info();
            create_info.pNext               = &debug_create_info;
        }

        if (vkCreateInstance(&create_info, nullptr, &instance_) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create instance");
        }

        has_GLFW_required_instance_extensions();
    }


    void Device::setup_debug_messenger() {
        if (!enable_validation_layers) return;
        const auto create_info = populate_debug_messenger_create_info();

        const auto func = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance_, "vkCreateDebugUtilsMessengerEXT")
        );
        if (!func ||
            func(instance_, &create_info, nullptr, &debug_messenger_) != VK_SUCCESS) {
            throw std::runtime_error("Failed to set up debug messenger");
        }
    }


    void Device::create_surface() {
        window_.create_window_surface(instance_, &surface_);
    }


    void Device::pick_physical_device() {
        uint32_t device_count = 0;
        vkEnumeratePhysicalDevices(instance_, &device_count, nullptr);
        if (device_count == 0) {
            throw std::runtime_error("Failed to find GPUs with Vulkan support");
        }
        std::cout << "Device count: " << device_count << std::endl;
        std::vector<VkPhysicalDevice> devices(device_count);
        vkEnumeratePhysicalDevices(instance_, &device_count, devices.data());

        if (const auto it = std::ranges::find_if(
                devices, [this](const VkPhysicalDevice d) {
                    return is_device_suitable(d);
                }
            );
            it != devices.end()
        )
            physical_device_ = *it;

        if (physical_device_ == VK_NULL_HANDLE) {
            throw std::runtime_error("Failed to find a suitable GPU");
        }

        vkGetPhysicalDeviceProperties(physical_device_, &properties);
        std::cout << "physical device: " << properties.deviceName << std::endl;
    }


    void Device::create_logical_device() {
        QueueFamilyIndices indices = find_queue_families(physical_device_);

        std::vector<VkDeviceQueueCreateInfo> queue_create_infos;

        std::set unique_queue_families = { indices.graphics_family, indices.present_family };

        float queue_priority = 1.0F;
        queue_create_infos.reserve(unique_queue_families.size());
        for (uint32_t queue_family : unique_queue_families) {
            queue_create_infos.push_back({
                .sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                .pNext            = nullptr,
                .flags            = 0,
                .queueFamilyIndex = queue_family,
                .queueCount       = 1,
                .pQueuePriorities = &queue_priority
            });
        }

        VkPhysicalDeviceFeatures device_features {};
        device_features.samplerAnisotropy = VK_TRUE;

        VkDeviceCreateInfo create_info {
            .sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
            .pNext                   = nullptr,
            .flags                   = 0,
            .queueCreateInfoCount    = static_cast<uint32_t>(queue_create_infos.size()),
            .pQueueCreateInfos       = queue_create_infos.data(),
            .enabledLayerCount       = 0,
            .ppEnabledLayerNames     = nullptr,
            .enabledExtensionCount   = static_cast<uint32_t>(device_extensions_.size()),
            .ppEnabledExtensionNames = device_extensions_.data(),
            .pEnabledFeatures        = &device_features
        };

        if (vkCreateDevice(physical_device_, &create_info, nullptr, &device_)
            != VK_SUCCESS) {
            throw std::runtime_error("Failed to create logical device");
        }

        vkGetDeviceQueue(device_, indices.graphics_family, 0, &graphics_queue_);
        vkGetDeviceQueue(device_, indices.present_family, 0, &present_queue_);
    }

    void Device::create_command_pool() {
        const QueueFamilyIndices queue_family_indices = find_physical_queue_families();

        const VkCommandPoolCreateInfo pool_info {
            .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .pNext = nullptr,
            .flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT |
                     VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
            .queueFamilyIndex = queue_family_indices.graphics_family
        };

        if (vkCreateCommandPool(device_, &pool_info, nullptr, &command_pool_)
            != VK_SUCCESS) {
            throw std::runtime_error("Failed to create command pool");
        }
    }

    bool Device::is_device_suitable(VkPhysicalDevice device) const {
        QueueFamilyIndices indices = find_queue_families(device);

        bool extensions_supported = check_device_extension_support(device);

        bool swap_chain_adequate = false;

        if (extensions_supported) {
            SwapChainSupportDetails swap_chain_support = query_swap_chain_support(device);

            swap_chain_adequate =
                !swap_chain_support.formats.empty() &&
                !swap_chain_support.present_modes.empty();
        }

        VkPhysicalDeviceFeatures supported_features;
        vkGetPhysicalDeviceFeatures(device, &supported_features);

        return indices.is_complete() &&
               extensions_supported &&
               swap_chain_adequate &&
               supported_features.samplerAnisotropy;
    }

    VkDebugUtilsMessengerCreateInfoEXT Device::populate_debug_messenger_create_info() {
        return {
            .sType           = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
            .pNext           = nullptr,
            .flags           = 0,
            .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
            .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
            .pfnUserCallback = debug_callback,
            .pUserData       = nullptr,
        };
    }


    bool Device::check_validation_layer_support() const {
        uint32_t layer_count = 0;
        vkEnumerateInstanceLayerProperties(&layer_count, nullptr);
        std::vector<VkLayerProperties> available_layers { layer_count };
        vkEnumerateInstanceLayerProperties(&layer_count, available_layers.data());

        for (const auto layer_name : validation_layers_) {
            const bool layer_found = std::ranges::any_of(
                available_layers,
                [layer_name](const auto &lp) {
                    return strcmp(layer_name, lp.layerName) == 0;
                }
            );
            if (!layer_found) return false;
        }

        return true;
    }

    std::vector<const char *> Device::required_extensions() const {
        uint32_t GLFW_extension_count = 0;

        const auto GLFW_extensions =
            glfwGetRequiredInstanceExtensions(&GLFW_extension_count);

        std::vector extensions(GLFW_extensions, GLFW_extensions + GLFW_extension_count);
        if (enable_validation_layers) {
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        }
        return extensions;
    }

    void Device::has_GLFW_required_instance_extensions() const {
        uint32_t extension_count = 0;
        vkEnumerateInstanceExtensionProperties(
            nullptr, &extension_count, nullptr
        );
        std::vector<VkExtensionProperties> extensions(extension_count);
        vkEnumerateInstanceExtensionProperties(
            nullptr, &extension_count, extensions.data()
        );

        std::cout << "available extensions:" << std::endl;
        std::unordered_set<std::string> available;
        for (const auto &[name, _] : extensions) {
            std::cout << "\t" << name << std::endl;
            available.insert(name);
        }

        std::cout << "required extensions:" << std::endl;
        for (const auto &required : required_extensions()) {
            std::cout << "\t" << required << std::endl;
            if (!available.contains(required)) {
                throw std::runtime_error("Missing required GLFW extension");
            }
        }
    }

    bool Device::check_device_extension_support(const VkPhysicalDevice device) const {
        uint32_t extensionCount;
        vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

        std::vector<VkExtensionProperties> availableExtensions(extensionCount);
        vkEnumerateDeviceExtensionProperties(
            device,
            nullptr,
            &extensionCount,
            availableExtensions.data());

        std::set<std::string> requiredExtensions(device_extensions_.begin(), device_extensions_.end());

        for (const auto &[name, _] : availableExtensions) {
            requiredExtensions.erase(name);
        }

        return requiredExtensions.empty();
    }

    QueueFamilyIndices Device::find_queue_families(const VkPhysicalDevice device) const {
        QueueFamilyIndices indices;

        uint32_t queue_family_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(
            device, &queue_family_count, nullptr
        );
        std::vector<VkQueueFamilyProperties> queue_families { queue_family_count };
        vkGetPhysicalDeviceQueueFamilyProperties(
            device, &queue_family_count, queue_families.data()
        );

        uint32_t i = 0;
        for (const auto &queue_family : queue_families) {
            if (queue_family.queueCount > 0 && queue_family.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                indices.graphics_family           = i;
                indices.graphics_family_has_value = true;
            }
            VkBool32 present_support = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface_, &present_support);
            if (queue_family.queueCount > 0 && present_support) {
                indices.present_family           = i;
                indices.present_family_has_value = true;
            }
            if (indices.is_complete()) break;
            i++;
        }
        return indices;
    }

    SwapChainSupportDetails Device::query_swap_chain_support(const VkPhysicalDevice device) const {
        SwapChainSupportDetails details;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface_, &details.capabilities);
        uint32_t format_count;
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface_, &format_count, nullptr);

        if (format_count) {
            details.formats.resize(format_count);
            vkGetPhysicalDeviceSurfaceFormatsKHR(
                device, surface_, &format_count, details.formats.data()
            );
        }

        uint32_t present_mode_count;
        vkGetPhysicalDeviceSurfacePresentModesKHR(
            device, surface_, &present_mode_count, nullptr
        );

        if (present_mode_count) {
            details.present_modes.resize(present_mode_count);
            vkGetPhysicalDeviceSurfacePresentModesKHR(
                device, surface_, &present_mode_count,
                details.present_modes.data()
            );
        }
        return details;
    }

    VkFormat Device::find_supported_format(
        const std::vector<VkFormat> &candidates,
        const VkImageTiling          tiling,
        const VkFormatFeatureFlags   features
    ) const {
        for (const auto format : candidates) {
            VkFormatProperties props;
            vkGetPhysicalDeviceFormatProperties(physical_device_, format, &props);

            if (tiling == VK_IMAGE_TILING_LINEAR &&
                (props.linearTilingFeatures & features) == features) {
                return format;
            }
            if (tiling == VK_IMAGE_TILING_OPTIMAL &&
                (props.optimalTilingFeatures & features) == features) {
                return format;
            }
        }
        throw std::runtime_error("failed to find supported format!");
    }

    uint32_t Device::find_memory_type(
        const uint32_t              type_filter,
        const VkMemoryPropertyFlags property_flags
    ) const {
        VkPhysicalDeviceMemoryProperties mem_properties;
        vkGetPhysicalDeviceMemoryProperties(physical_device_, &mem_properties);
        for (uint32_t i = 0; i < mem_properties.memoryTypeCount; i++) {
            if (type_filter & (1 << i) &&
                (mem_properties.memoryTypes[i].propertyFlags & property_flags) == property_flags) {
                return i;
            }
        }
        throw std::runtime_error("failed to find suitable memory type!");
    }

    void Device::create_buffer(
        const VkDeviceSize          size,
        const VkBufferUsageFlags    usage,
        const VkMemoryPropertyFlags property_flags,
        VkBuffer &                  buffer,
        VkDeviceMemory &            buffer_memory
    ) const {
        const VkBufferCreateInfo buffer_info {
            .sType                 = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .pNext                 = nullptr,
            .flags                 = 0,
            .size                  = size,
            .usage                 = usage,
            .sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
            .queueFamilyIndexCount = 0,
            .pQueueFamilyIndices   = nullptr
        };

        if (vkCreateBuffer(device_, &buffer_info, nullptr, &buffer)
            != VK_SUCCESS) {
            throw std::runtime_error("failed to create vertex buffer!");
        }

        VkMemoryRequirements mem_requirements;
        vkGetBufferMemoryRequirements(device_, buffer, &mem_requirements);

        const VkMemoryAllocateInfo alloc_info {
            .sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .pNext           = nullptr,
            .allocationSize  = mem_requirements.size,
            .memoryTypeIndex = find_memory_type(mem_requirements.memoryTypeBits, property_flags)
        };

        if (vkAllocateMemory(device_, &alloc_info, nullptr, &buffer_memory)
            != VK_SUCCESS) {
            throw std::runtime_error("Failed to allocate vertex buffer memory");
        }

        vkBindBufferMemory(device_, buffer, buffer_memory, 0);
    }

    VkCommandBuffer Device::begin_single_time_commands() const {
        const VkCommandBufferAllocateInfo alloc_info {
            .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .pNext              = nullptr,
            .commandPool        = command_pool_,
            .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = 1
        };

        VkCommandBuffer command_buffer;
        vkAllocateCommandBuffers(device_, &alloc_info, &command_buffer);

        constexpr VkCommandBufferBeginInfo begin_info {
            .sType            = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .pNext            = nullptr,
            .flags            = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
            .pInheritanceInfo = nullptr
        };

        vkBeginCommandBuffer(command_buffer, &begin_info);
        return command_buffer;
    }

    void Device::end_single_time_commands(const VkCommandBuffer command_buffer) const {
        vkEndCommandBuffer(command_buffer);

        const VkSubmitInfo submitInfo {
            .sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO,
            .pNext                = nullptr,
            .waitSemaphoreCount   = 0,
            .pWaitSemaphores      = nullptr,
            .pWaitDstStageMask    = nullptr,
            .commandBufferCount   = 1,
            .pCommandBuffers      = &command_buffer,
            .signalSemaphoreCount = 0,
            .pSignalSemaphores    = nullptr
        };

        vkQueueSubmit(graphics_queue_, 1, &submitInfo, VK_NULL_HANDLE);
        vkQueueWaitIdle(graphics_queue_);

        vkFreeCommandBuffers(device_, command_pool_, 1, &command_buffer);
    }

    void Device::copy_buffer(
        const VkBuffer     src,
        const VkBuffer     dst,
        const VkDeviceSize size
    ) const {
        const VkCommandBuffer command_buffer = begin_single_time_commands();

        const VkBufferCopy copy_region {
            .srcOffset = 0,
            .dstOffset = 0,
            .size      = size
        };
        vkCmdCopyBuffer(command_buffer, src, dst, 1, &copy_region);

        end_single_time_commands(command_buffer);
    }

    void Device::copy_buffer_to_image(
        const VkBuffer buffer,
        const VkImage  image,
        const uint32_t width,
        const uint32_t height,
        const uint32_t layer_count
    ) const {
        const VkCommandBuffer command_buffer = begin_single_time_commands();

        const VkBufferImageCopy region {
            .bufferOffset      = 0,
            .bufferRowLength   = 0,
            .bufferImageHeight = 0,
            .imageSubresource {
                .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                .mipLevel       = 0,
                .baseArrayLayer = 0,
                .layerCount     = layer_count,
            },
            .imageOffset = { .x = 0, .y = 0, .z = 0 },
            .imageExtent = { .width = width, .height = height, .depth = 1 },
        };

        vkCmdCopyBufferToImage(
            command_buffer,
            buffer,
            image,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            1,
            &region
        );
        end_single_time_commands(command_buffer);
    }

    void Device::create_image_with_info(
        const VkImageCreateInfo &   image_info,
        const VkMemoryPropertyFlags property_flags,
        VkImage &                   image,
        VkDeviceMemory &            image_memory
    ) const {
        if (vkCreateImage(device_, &image_info, nullptr, &image) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create image");
        }

        VkMemoryRequirements mem_requirements;
        vkGetImageMemoryRequirements(device_, image, &mem_requirements);

        const VkMemoryAllocateInfo alloc_info {
            .sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .pNext           = nullptr,
            .allocationSize  = mem_requirements.size,
            .memoryTypeIndex = find_memory_type(mem_requirements.memoryTypeBits, property_flags)
        };

        if (vkAllocateMemory(device_, &alloc_info, nullptr, &image_memory) != VK_SUCCESS) {
            throw std::runtime_error("failed to allocate image memory!");
        }

        if (vkBindImageMemory(device_, image, image_memory, 0) != VK_SUCCESS) {
            throw std::runtime_error("failed to bind image memory!");
        }
    }
} // namespace lve
