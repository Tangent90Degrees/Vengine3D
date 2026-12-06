/**
 * Vengine3D keyboard_movement_controller.h
 * Created by Victor Liu on 12/6/26.
 */

#ifndef VENGINE3D_KEYBOARD_MOVEMENT_CONTROLLER_H
#define VENGINE3D_KEYBOARD_MOVEMENT_CONTROLLER_H

#include "game_object.h"

namespace Vengine {
    class KeyboardMovementController {
    public:
        struct KeyMappingSet {
            using key_t = int;

            key_t move_left     = GLFW_KEY_A;
            key_t move_right    = GLFW_KEY_D;
            key_t move_forward  = GLFW_KEY_W;
            key_t move_backward = GLFW_KEY_S;
            key_t move_up       = GLFW_KEY_SPACE;
            key_t move_down     = GLFW_KEY_LEFT_SHIFT;

            key_t look_left  = GLFW_KEY_LEFT;
            key_t look_right = GLFW_KEY_RIGHT;
            key_t look_up    = GLFW_KEY_UP;
            key_t look_down  = GLFW_KEY_DOWN;
        };

        KeyMappingSet keys;
        float         move_speed = 3.F;
        float         look_speed = 1.5F;

        void move_in_plane_XZ(GLFWwindow *window, float dt, GameObject &obj) const;
    };
} // Vengine

#endif //VENGINE3D_KEYBOARD_MOVEMENT_CONTROLLER_H
