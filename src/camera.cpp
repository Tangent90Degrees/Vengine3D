/**
 * Vengine3D camera.cpp
 * Created by Victor Liu on 12/6/26.
 */

#include "camera.h"

namespace Vengine {
    void Camera::set_orthographic(
        const float left,
        const float right,
        const float top,
        const float bottom,
        const float near,
        const float far
    ) {
        projection_mat_ = glm::mat4 { 1.F };

        projection_mat_[0][0] = 2.F / (right - left);
        projection_mat_[1][1] = 2.F / (bottom - top);
        projection_mat_[2][2] = 1.F / (far - near);

        projection_mat_[3][0] = -(right + left) / (right - left);
        projection_mat_[3][1] = -(bottom + top) / (bottom - top);
        projection_mat_[3][2] = -near / (far - near);
    }


    void Camera::set_prospective(
        const float fov_y,
        const float aspect,
        const float near,
        const float far
    ) {
        assert(glm::abs(aspect - std::numeric_limits<float>::epsilon()) > 0.F);
        const float tan_half_fov_y = std::tan(fov_y / 2.F);

        projection_mat_       = glm::mat4 { 0.F };
        projection_mat_[0][0] = 1.F / (aspect * tan_half_fov_y);
        projection_mat_[1][1] = 1.F / tan_half_fov_y;
        projection_mat_[2][2] = far / (far - near);
        projection_mat_[2][3] = 1.F;
        projection_mat_[3][2] = -(far * near) / (far - near);
    }
} // Vengine
