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
            auto transform = glm::translate(glm::mat4(1.F), translation);

            transform = glm::rotate(transform, rotation.y, { 0.F, 1.F, 0.F });
            transform = glm::rotate(transform, rotation.x, { 1.F, 0.F, 0.F });
            transform = glm::rotate(transform, rotation.z, { 0.F, 0.F, 1.F });

            transform = glm::scale(transform, scale);
            return transform;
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
