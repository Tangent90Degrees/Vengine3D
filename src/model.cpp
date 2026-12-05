/**
 * Vengine model.cpp
 * Created by Victor Liu on 12/1/26.
 */

#include "model.h"

namespace Vengine {
    std::vector<VkVertexInputBindingDescription> Model::Vertex::binding_descriptions() {
        return {
            {
                .binding   = 0,
                .stride    = sizeof(Vertex),
                .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
            }
        };
    }


    std::vector<VkVertexInputAttributeDescription> Model::Vertex::attribute_descriptions() {
        return {
            {
                .location = 0,
                .binding  = 0,
                .format   = VK_FORMAT_R32G32B32_SFLOAT,
                .offset   = offsetof(Vertex, position)
            },
            {
                .location = 1,
                .binding  = 0,
                .format   = VK_FORMAT_R32G32B32_SFLOAT,
                .offset   = offsetof(Vertex, color)
            }
        };
    }


    Model::Model(Device &device, const std::vector<Vertex> &vertices)
        : device_(device) {
        create_vertex_buffer(vertices);
    }


    Model::~Model() {
        vkDestroyBuffer(device_.device(), vertex_buffer_, nullptr);
        vkFreeMemory(device_.device(), vertex_buffer_memory_, nullptr);
    }


    void Model::bind(const VkCommandBuffer command_buffer) const {
        const VkBuffer         buffers[] { vertex_buffer_ };
        constexpr VkDeviceSize offsets[] { 0 };
        vkCmdBindVertexBuffers(command_buffer, 0, 1, buffers, offsets);
    }


    void Model::draw(const VkCommandBuffer command_buffer) const {
        vkCmdDraw(command_buffer, vertex_count_, 1, 0, 0);
    }


    void Model::create_vertex_buffer(const std::vector<Vertex> &vertices) {
        vertex_count_ = static_cast<uint32_t>(vertices.size());
        assert(vertex_count_ >= 3 && "Vertex count must be greater than 3");
        const VkDeviceSize buffer_size = sizeof(Vertex) * vertex_count_;
        device_.create_buffer(
            buffer_size,
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            vertex_buffer_,
            vertex_buffer_memory_
        );

        void *data;
        vkMapMemory(device_.device(), vertex_buffer_memory_, 0, buffer_size, 0, &data);
        memcpy(data, vertices.data(), buffer_size);
        vkUnmapMemory(device_.device(), vertex_buffer_memory_);
    }
} // Vengine
