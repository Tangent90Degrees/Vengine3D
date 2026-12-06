/**
 * Vengine application.cpp
 * Created by Victor Liu on 11/23/26.
 */

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include <chrono>

#include "application.h"
#include "camera.h"
#include "keyboard_movement_controller.h"
#include "simple_render_system.h"

namespace Vengine {
    Application::Application() {
        load_game_objects();
    }

    Application::~Application() = default;

    void Application::run() {
        const SimpleRenderSystem simple_render_system {
            device_, renderer_.swap_chain_render_pass()
        };
        Camera camera;

        auto                       viewer_obj = GameObject::create();
        KeyboardMovementController cam_controller;

        auto current_time = std::chrono::high_resolution_clock::now();

        while (!window_.should_close()) {
            glfwPollEvents();

            const auto  new_time   = std::chrono::high_resolution_clock::now();
            const float delta_time = std::chrono::duration<float>(new_time - current_time).count();
            current_time           = new_time;

            // delta_time = glm::min(delta_time, MAX_DELTA_TIME);

            cam_controller.move_in_plane_XZ(window_, delta_time, viewer_obj);
            camera.set_view_YXZ(viewer_obj.transform.translation, viewer_obj.transform.rotation);

            const float aspect = renderer_.aspect_ratio();
            camera.set_prospective(glm::radians(50.F), aspect, .1F, 10.F);


            if (const auto command_buffer = renderer_.begin_frame()) {
                // begin offscreen shadow pass
                // render shadow casting objects
                // end offscreen shadow pass

                renderer_.begin_swap_chain_render_pass(command_buffer);
                simple_render_system.render_game_objects(command_buffer, game_objects_, camera);
                renderer_.end_swap_chain_render_pass(command_buffer);
                renderer_.end_frame();
            }
        }
        vkDeviceWaitIdle(device_.device());
    }

    /**
     * A temporary helper function, creates a 1 * 1 * 1 cube centered at offset
     */
    static std::unique_ptr<Model> create_cube_model(Device &device, const glm::vec3 offset) {
        std::vector<Model::Vertex> vertices {
            // left face (white)
            { .position = { -.5f, -.5f, -.5f }, .color = { .9f, .9f, .9f } },
            { .position = { -.5f, .5f, .5f }, .color = { .9f, .9f, .9f } },
            { .position = { -.5f, -.5f, .5f }, .color = { .9f, .9f, .9f } },
            { .position = { -.5f, -.5f, -.5f }, .color = { .9f, .9f, .9f } },
            { .position = { -.5f, .5f, -.5f }, .color = { .9f, .9f, .9f } },
            { .position = { -.5f, .5f, .5f }, .color = { .9f, .9f, .9f } },

            // right face (yellow)
            { .position = { .5f, -.5f, -.5f }, .color = { .8f, .8f, .1f } },
            { .position = { .5f, .5f, .5f }, .color = { .8f, .8f, .1f } },
            { .position = { .5f, -.5f, .5f }, .color = { .8f, .8f, .1f } },
            { .position = { .5f, -.5f, -.5f }, .color = { .8f, .8f, .1f } },
            { .position = { .5f, .5f, -.5f }, .color = { .8f, .8f, .1f } },
            { .position = { .5f, .5f, .5f }, .color = { .8f, .8f, .1f } },

            // top face (orange, remember y-axis points down)
            { .position = { -.5f, -.5f, -.5f }, .color = { .9f, .6f, .1f } },
            { .position = { .5f, -.5f, .5f }, .color = { .9f, .6f, .1f } },
            { .position = { -.5f, -.5f, .5f }, .color = { .9f, .6f, .1f } },
            { .position = { -.5f, -.5f, -.5f }, .color = { .9f, .6f, .1f } },
            { .position = { .5f, -.5f, -.5f }, .color = { .9f, .6f, .1f } },
            { .position = { .5f, -.5f, .5f }, .color = { .9f, .6f, .1f } },

            // bottom face (red)
            { .position = { -.5f, .5f, -.5f }, .color = { .8f, .1f, .1f } },
            { .position = { .5f, .5f, .5f }, .color = { .8f, .1f, .1f } },
            { .position = { -.5f, .5f, .5f }, .color = { .8f, .1f, .1f } },
            { .position = { -.5f, .5f, -.5f }, .color = { .8f, .1f, .1f } },
            { .position = { .5f, .5f, -.5f }, .color = { .8f, .1f, .1f } },
            { .position = { .5f, .5f, .5f }, .color = { .8f, .1f, .1f } },

            // nose face (blue)
            { .position = { -.5f, -.5f, 0.5f }, .color = { .1f, .1f, .8f } },
            { .position = { .5f, .5f, 0.5f }, .color = { .1f, .1f, .8f } },
            { .position = { -.5f, .5f, 0.5f }, .color = { .1f, .1f, .8f } },
            { .position = { -.5f, -.5f, 0.5f }, .color = { .1f, .1f, .8f } },
            { .position = { .5f, -.5f, 0.5f }, .color = { .1f, .1f, .8f } },
            { .position = { .5f, .5f, 0.5f }, .color = { .1f, .1f, .8f } },

            // tail face (green)
            { .position = { -.5f, -.5f, -0.5f }, .color = { .1f, .8f, .1f } },
            { .position = { .5f, .5f, -0.5f }, .color = { .1f, .8f, .1f } },
            { .position = { -.5f, .5f, -0.5f }, .color = { .1f, .8f, .1f } },
            { .position = { -.5f, -.5f, -0.5f }, .color = { .1f, .8f, .1f } },
            { .position = { .5f, -.5f, -0.5f }, .color = { .1f, .8f, .1f } },
            { .position = { .5f, .5f, -0.5f }, .color = { .1f, .8f, .1f } },
        };
        for (auto &[position, color] : vertices) {
            position += offset;
        }
        return std::make_unique<Model>(device, vertices);
    }


    void Application::load_game_objects() {
        const std::shared_ptr model = create_cube_model(device_, { 0.F, 0.F, 0.F });

        auto cube = GameObject::create();

        cube.model                 = model;
        cube.transform.translation = { 0.F, 0.F, 2.5F };
        cube.transform.scale       = { .5F, .5F, .5F };
        game_objects_.push_back(std::move(cube));
    }
}
