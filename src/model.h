/**
 * Vengine model.h
 * Created by Victor Liu on 12/1/26.
 */

#ifndef VENGINE_MODEL_H
#define VENGINE_MODEL_H

#include <filesystem>
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include "device.h"

namespace Vengine {
    class Model {
    public:
        struct Vertex {
            glm::vec3 position;
            glm::vec3 color;
            glm::vec3 normal;
            glm::vec2 uv;

            static std::vector<VkVertexInputBindingDescription>   binding_descriptions();
            static std::vector<VkVertexInputAttributeDescription> attribute_descriptions();

            bool operator==(const Vertex &other) const {
                return position == other.position &&
                       color == other.color &&
                       normal == other.normal &&
                       uv == other.uv;
            }
        };

        struct Builder {
            std::vector<Vertex>   vertices;
            std::vector<uint32_t> indices;

            void load(const std::filesystem::path &path);
        };

        Model(Device &device, const Builder &builder);
        ~Model();

        static std::unique_ptr<Model> create_from_file(Device &device, const std::filesystem::path &path);

        Model(const Model &)            = delete;
        Model &operator=(const Model &) = delete;

        void bind(VkCommandBuffer command_buffer) const;
        void draw(VkCommandBuffer command_buffer) const;

    private:
        Device &device_;

        VkBuffer       vertex_buffer_        = VK_NULL_HANDLE;
        VkDeviceMemory vertex_buffer_memory_ = VK_NULL_HANDLE;
        uint32_t       vertex_count_         = 0;

        bool has_index_buffer_ = false;

        VkBuffer       index_buffer_        = VK_NULL_HANDLE;
        VkDeviceMemory index_buffer_memory_ = VK_NULL_HANDLE;
        uint32_t       index_count_         = 0;

        void create_vertex_buffer(const std::vector<Vertex> &vertices);
        void create_index_buffer(const std::vector<uint32_t> &indices);
    };
} // Vengine

#endif //VENGINE_MODEL_H
