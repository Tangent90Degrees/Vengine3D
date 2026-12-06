/**
 * Vengine game_object.h
 * Created by Victor Liu on 12/4/26.
 */

#ifndef VENGINE_GAME_OBJECT_H
#define VENGINE_GAME_OBJECT_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "model.h"

namespace Vengine {
    struct TransformComponent {
        glm::vec3 translation = { 0.F, 0.F, 0.F };
        glm::vec3 rotation    = { 0.F, 0.F, 0.F };
        glm::vec3 scale       = { 1.F, 1.F, 1.F };

        /**
         * Calculates the transformation 4 * 4 matrix
         * @return The matrix corresponds to translate * Ry * Rx * Rz * scale transformation
         */
        [[nodiscard]] glm::mat4 mat() const {
            // auto transform = glm::translate(glm::mat4(1.F), translation);
            //
            // transform = glm::rotate(transform, rotation.y, { 0.F, 1.F, 0.F });
            // transform = glm::rotate(transform, rotation.x, { 1.F, 0.F, 0.F });
            // transform = glm::rotate(transform, rotation.z, { 0.F, 0.F, 1.F });
            //
            // transform = glm::scale(transform, scale);
            // return transform;
            const float c3 = glm::cos(rotation.z);
            const float s3 = glm::sin(rotation.z);
            const float c2 = glm::cos(rotation.x);
            const float s2 = glm::sin(rotation.x);
            const float c1 = glm::cos(rotation.y);
            const float s1 = glm::sin(rotation.y);
            return {
                {
                    scale.x * (c1 * c3 + s1 * s2 * s3),
                    scale.x * (c2 * s3),
                    scale.x * (c1 * s2 * s3 - c3 * s1),
                    0.F
                },
                {
                    scale.y * (c3 * s1 * s2 - c1 * s3),
                    scale.y * (c2 * c3),
                    scale.y * (c1 * c3 * s2 + s1 * s3),
                    0.F
                },
                {
                    scale.z * (c2 * s1),
                    scale.z * -s2,
                    scale.z * (c1 * c2),
                    0.F
                },
                {
                    translation.x,
                    translation.y,
                    translation.z,
                    1.F
                }
            };
        }
    };

    class GameObject {
    public:
        using id_t = uint32_t;

        static GameObject create() {
            static id_t current_id = 0;
            return GameObject { current_id++ };
        }

        GameObject(const GameObject &) = delete;
        GameObject(GameObject &&)      = default;

        GameObject &operator=(const GameObject &) = delete;
        GameObject &operator=(GameObject &&)      = default;

        // [[nodiscard]] id_t id() const { return id_; }

        std::shared_ptr<Model> model;
        glm::vec3              color = { 0.F, 0.F, 0.F };
        TransformComponent     transform;

    private:
        explicit GameObject(const id_t id)
            : id_(id) {
        }

        id_t id_;
    };
} // Vengine

#endif //VENGINE_GAME_OBJECT_H
