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


    void Camera::set_view_direction(
        const glm::vec3 position,
        const glm::vec3 direction,
        const glm::vec3 up
    ) {
        const auto w = glm::normalize(direction);
        const auto u = glm::normalize(glm::cross(w, up));
        const auto v = glm::cross(w, u);

        view_mat_ = { 1.f };

        view_mat_[0][0] = u.x;
        view_mat_[1][0] = u.y;
        view_mat_[2][0] = u.z;
        view_mat_[0][1] = v.x;
        view_mat_[1][1] = v.y;
        view_mat_[2][1] = v.z;
        view_mat_[0][2] = w.x;
        view_mat_[1][2] = w.y;
        view_mat_[2][2] = w.z;
        view_mat_[3][0] = -glm::dot(u, position);
        view_mat_[3][1] = -glm::dot(v, position);
        view_mat_[3][2] = -glm::dot(w, position);
    }


    void Camera::set_view_target(
        const glm::vec3 position,
        const glm::vec3 target,
        const glm::vec3 up
    ) {
        set_view_direction(position, target - position, up);
    }


    void Camera::set_view_YXZ(const glm::vec3 position, const glm::vec3 rotation) {
        const float c3 = glm::cos(rotation.z);
        const float s3 = glm::sin(rotation.z);
        const float c2 = glm::cos(rotation.x);
        const float s2 = glm::sin(rotation.x);
        const float c1 = glm::cos(rotation.y);
        const float s1 = glm::sin(rotation.y);

        const glm::vec3 u { (c1 * c3 + s1 * s2 * s3), (c2 * s3), (c1 * s2 * s3 - c3 * s1) };
        const glm::vec3 v { (c3 * s1 * s2 - c1 * s3), (c2 * c3), (c1 * c3 * s2 + s1 * s3) };
        const glm::vec3 w { (c2 * s1), (-s2), (c1 * c2) };

        view_mat_ = { 1.f };

        view_mat_[0][0] = u.x;
        view_mat_[1][0] = u.y;
        view_mat_[2][0] = u.z;
        view_mat_[0][1] = v.x;
        view_mat_[1][1] = v.y;
        view_mat_[2][1] = v.z;
        view_mat_[0][2] = w.x;
        view_mat_[1][2] = w.y;
        view_mat_[2][2] = w.z;
        view_mat_[3][0] = -glm::dot(u, position);
        view_mat_[3][1] = -glm::dot(v, position);
        view_mat_[3][2] = -glm::dot(w, position);
    }
} // Vengine
