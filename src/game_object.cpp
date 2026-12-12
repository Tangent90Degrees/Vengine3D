/**
* Vengine game_object.cpp
 * Created by Victor Liu on 12/4/26.
 */

#include "game_object.h"

namespace Vengine {
    glm::mat4 TransformComponent::mat() const {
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

    glm::mat3 TransformComponent::normal_mat() const {
        const float c3 = glm::cos(rotation.z);
        const float s3 = glm::sin(rotation.z);
        const float c2 = glm::cos(rotation.x);
        const float s2 = glm::sin(rotation.x);
        const float c1 = glm::cos(rotation.y);
        const float s1 = glm::sin(rotation.y);

        const glm::vec3 inv_scale = 1.F / scale;

        return {
            {
                inv_scale.x * (c1 * c3 + s1 * s2 * s3),
                inv_scale.x * (c2 * s3),
                inv_scale.x * (c1 * s2 * s3 - c3 * s1)
            },
            {
                inv_scale.y * (c3 * s1 * s2 - c1 * s3),
                inv_scale.y * (c2 * c3),
                inv_scale.y * (c1 * c3 * s2 + s1 * s3)
            },
            {
                inv_scale.z * (c2 * s1),
                inv_scale.z * -s2,
                inv_scale.z * (c1 * c2)
            }
        };
    }
} // Vengine
