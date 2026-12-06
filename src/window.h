/**
 * Vengine window.h
 * Created by Victor Liu on 11/23/26.
 */

#ifndef VENGINE_WINDOW_H
#define VENGINE_WINDOW_H

#include <string>
#include <vulkan/vulkan.h>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

namespace Vengine {
    class Window {
    public:
        /**
         * Creates a window with GLFW initialized.
         * @param width The width of this window
         * @param height The height of this window
         * @param title The text displayed in the title bar
         */
        Window(int width, int height, std::string title);
        ~Window();

        Window(const Window &)            = delete;
        Window &operator=(const Window &) = delete;

        operator GLFWwindow *() const { return window_; }

        [[nodiscard]] bool should_close() const { return glfwWindowShouldClose(window_); }
        [[nodiscard]] bool was_resized() const { return framebuffer_resized_; }

        [[nodiscard]] VkExtent2D extent() const {
            return {
                .width  = static_cast<uint32_t>(width_),
                .height = static_cast<uint32_t>(height_)
            };
        }

        void create_window_surface(VkInstance instance, VkSurfaceKHR *surface) const;
        void reset_window_resized_flag() { framebuffer_resized_ = false; }

    private:
        static void framebuffer_resize_callback(GLFWwindow *window, int width, int height);

        GLFWwindow *window_;
        std::string title_;

        int  width_;
        int  height_;
        bool framebuffer_resized_ = false;
    };
}


#endif // VENGINE_WINDOW_H
