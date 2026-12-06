/**
 * Vengine3D keyboard_movement_controller.cpp
 * Created by Victor Liu on 12/6/26.
 */

#include "keyboard_movement_controller.h"

namespace Vengine {
    void KeyboardMovementController::move_in_plane_XZ(GLFWwindow *window, float dt, GameObject &obj) const {
        glm::vec3 rotation { 0.F };

        if (glfwGetKey(window, keys.look_right) == GLFW_PRESS) {
            rotation.y += 1.F;
        }
        if (glfwGetKey(window, keys.look_left) == GLFW_PRESS) {
            rotation.y -= 1.F;
        }
        if (glfwGetKey(window, keys.look_up) == GLFW_PRESS) {
            rotation.x += 1.F;
        }
        if (glfwGetKey(window, keys.look_down) == GLFW_PRESS) {
            rotation.x -= 1.F;
        }

        if (glm::dot(rotation, rotation) > std::numeric_limits<float>::epsilon()) {
            obj.transform.rotation += look_speed * dt * glm::normalize(rotation);
        }

        // limit pitch values between about +/- 85ish degrees
        obj.transform.rotation.x = glm::clamp(obj.transform.rotation.x, -1.5F, 1.5F);
        obj.transform.rotation.y = glm::mod(obj.transform.rotation.y, glm::two_pi<float>());

        const float         yaw = obj.transform.rotation.y;
        const glm::vec3     forward_dir { sin(yaw), 0.F, cos(yaw) };
        const glm::vec3     right_dir { forward_dir.z, 0.F, -forward_dir.x };
        constexpr glm::vec3 up_dir { 0.F, -1.F, 0.F };

        glm::vec3 move_dir { 0.F };
        if (glfwGetKey(window, keys.move_forward) == GLFW_PRESS) {
            move_dir += forward_dir;
        }
        if (glfwGetKey(window, keys.move_backward) == GLFW_PRESS) {
            move_dir -= forward_dir;
        }
        if (glfwGetKey(window, keys.move_right) == GLFW_PRESS) {
            move_dir += right_dir;
        }
        if (glfwGetKey(window, keys.move_left) == GLFW_PRESS) {
            move_dir -= right_dir;
        }
        if (glfwGetKey(window, keys.move_up) == GLFW_PRESS) {
            move_dir += up_dir;
        }
        if (glfwGetKey(window, keys.move_down) == GLFW_PRESS) {
            move_dir -= up_dir;
        }

        if (glm::dot(move_dir, move_dir) > std::numeric_limits<float>::epsilon()) {
            obj.transform.translation += move_speed * dt * glm::normalize(move_dir);
        }
    }
} // Vengine
