/**
 * Vengine3D camera.h
 * Created by Victor Liu on 12/6/26.
 */

#ifndef VENGINE3D_CAMERA_H
#define VENGINE3D_CAMERA_H

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

namespace Vengine {
    class Camera {
    public:
        void set_orthographic(float left, float right, float top, float bottom, float near, float far);
        void set_prospective(float fov_y, float aspect, float near, float far);

        [[nodiscard]] glm::mat4 projection_mat() const { return projection_mat_; }

    private:
        glm::mat4 projection_mat_ { 1.F };
    };
} // Vengine

#endif //VENGINE3D_CAMERA_H
