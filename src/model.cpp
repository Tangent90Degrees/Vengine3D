/**
 * Vengine model.cpp
 * Created by Victor Liu on 12/1/26.
 */


#include <iostream>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>

#include "model.h"
#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"
#include "utils.h"

template <>
struct std::hash<Vengine::Model::Vertex> {
    size_t operator()(const Vengine::Model::Vertex &vertex) const noexcept {
        size_t seed = 0;
        Vengine::hash_combine(seed, vertex.position, vertex.color, vertex.uv);
        return seed;
    }
};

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
        std::vector<VkVertexInputAttributeDescription> attribute_descriptions;
        attribute_descriptions.push_back({
            .location = 0,
            .binding  = 0,
            .format   = VK_FORMAT_R32G32B32_SFLOAT,
            .offset   = offsetof(Vertex, position)
        });
        attribute_descriptions.push_back({
            .location = 1,
            .binding  = 0,
            .format   = VK_FORMAT_R32G32B32_SFLOAT,
            .offset   = offsetof(Vertex, color)
        });
        attribute_descriptions.push_back({
            .location = 2,
            .binding  = 0,
            .format   = VK_FORMAT_R32G32B32_SFLOAT,
            .offset   = offsetof(Vertex, normal)
        });
        attribute_descriptions.push_back({
            .location = 3,
            .binding  = 0,
            .format   = VK_FORMAT_R32G32_SFLOAT,
            .offset   = offsetof(Vertex, uv)
        });

        return attribute_descriptions;
    }


    void Model::Builder::load(const std::filesystem::path &path) {
        tinyobj::attrib_t                attrib;
        std::vector<tinyobj::shape_t>    shapes;
        std::vector<tinyobj::material_t> materials;
        std::string                      warn, err;

        if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, path.c_str())) {
            throw std::runtime_error(warn + err);
        }

        vertices.clear();
        indices.clear();

        std::unordered_map<Vertex, uint32_t> unique_vertices;

        for (const auto &shape : shapes) {
            for (const auto &[vertex_index, normal_index, tex_coord_index]
                 : shape.mesh.indices) {
                Vertex vertex = {};

                if (vertex_index >= 0) {
                    vertex.position = {
                        attrib.vertices[3 * vertex_index + 0],
                        attrib.vertices[3 * vertex_index + 1],
                        attrib.vertices[3 * vertex_index + 2]
                    };

                    vertex.color = {
                        attrib.colors[3 * vertex_index + 0],
                        attrib.colors[3 * vertex_index + 1],
                        attrib.colors[3 * vertex_index + 2]
                    };
                }

                if (normal_index >= 0) {
                    vertex.normal = {
                        attrib.normals[3 * normal_index + 0],
                        attrib.normals[3 * normal_index + 1],
                        attrib.normals[3 * normal_index + 2]
                    };
                }

                if (tex_coord_index >= 0) {
                    vertex.uv = {
                        attrib.texcoords[2 * tex_coord_index + 0],
                        attrib.texcoords[2 * tex_coord_index + 1]
                    };
                }

                if (!unique_vertices.contains(vertex)) {
                    unique_vertices[vertex] = static_cast<uint32_t>(vertices.size());
                    vertices.push_back(vertex);
                }
                indices.push_back(unique_vertices[vertex]);
            }
        }
    }


    Model::Model(Device &device, const Builder &builder)
        : device_(device) {
        create_vertex_buffer(builder.vertices);
        create_index_buffer(builder.indices);
    }

    Model::~Model() {
        vkDestroyBuffer(device_.device(), vertex_buffer_, nullptr);
        vkFreeMemory(device_.device(), vertex_buffer_memory_, nullptr);

        if (has_index_buffer_) {
            vkDestroyBuffer(device_.device(), index_buffer_, nullptr);
            vkFreeMemory(device_.device(), index_buffer_memory_, nullptr);
        }
    }

    std::unique_ptr<Model> Model::create_from_file(Device &device, const std::filesystem::path &path) {
        Builder builder;
        builder.load(path);
        std::cout << "Vertex count: " << builder.vertices.size() << std::endl;
        return std::make_unique<Model>(device, builder);
    }


    void Model::bind(const VkCommandBuffer command_buffer) const {
        const VkBuffer         buffers[] { vertex_buffer_ };
        constexpr VkDeviceSize offsets[] { 0 };
        vkCmdBindVertexBuffers(command_buffer, 0, 1, buffers, offsets);

        if (has_index_buffer_) {
            vkCmdBindIndexBuffer(command_buffer, index_buffer_, 0, VK_INDEX_TYPE_UINT32);
        }
    }


    void Model::draw(const VkCommandBuffer command_buffer) const {
        if (has_index_buffer_) {
            vkCmdDrawIndexed(
                command_buffer,
                index_count_,
                1,
                0,
                0,
                0
            );
        } else {
            vkCmdDraw(
                command_buffer,
                vertex_count_,
                1,
                0,
                0
            );
        }
    }


    void Model::create_vertex_buffer(const std::vector<Vertex> &vertices) {
        vertex_count_ = static_cast<uint32_t>(vertices.size());
        assert(vertex_count_ >= 3 && "Vertex count must be greater than 3");
        const VkDeviceSize buffer_size = sizeof(Vertex) * vertex_count_;

        VkBuffer       staging_buffer;
        VkDeviceMemory staging_buffer_memory;

        device_.create_buffer(
            buffer_size,
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            staging_buffer,
            staging_buffer_memory
        );

        void *data;
        vkMapMemory(device_.device(), staging_buffer_memory, 0, buffer_size, 0, &data);
        memcpy(data, vertices.data(), buffer_size);
        vkUnmapMemory(device_.device(), staging_buffer_memory);

        device_.create_buffer(
            buffer_size,
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            vertex_buffer_,
            vertex_buffer_memory_
        );

        device_.copy_buffer(staging_buffer, vertex_buffer_, buffer_size);

        vkDestroyBuffer(device_.device(), staging_buffer, nullptr);
        vkFreeMemory(device_.device(), staging_buffer_memory, nullptr);
    }


    void Model::create_index_buffer(const std::vector<uint32_t> &indices) {
        index_count_      = static_cast<uint32_t>(indices.size());
        has_index_buffer_ = index_count_ > 0;

        if (!has_index_buffer_) return;

        const VkDeviceSize buffer_size = sizeof(uint32_t) * index_count_;

        VkBuffer       staging_buffer;
        VkDeviceMemory staging_buffer_memory;

        device_.create_buffer(
            buffer_size,
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            staging_buffer,
            staging_buffer_memory
        );

        void *data;
        vkMapMemory(device_.device(), staging_buffer_memory, 0, buffer_size, 0, &data);
        memcpy(data, indices.data(), buffer_size);
        vkUnmapMemory(device_.device(), staging_buffer_memory);

        device_.create_buffer(
            buffer_size,
            VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            index_buffer_,
            index_buffer_memory_
        );

        device_.copy_buffer(staging_buffer, index_buffer_, buffer_size);

        vkDestroyBuffer(device_.device(), staging_buffer, nullptr);
        vkFreeMemory(device_.device(), staging_buffer_memory, nullptr);
    }
} // Vengine
