#include "Camera.h"

#include <algorithm>
#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace
{
const glm::vec3 WORLD_UP(0.0f, 1.0f, 0.0f);
}

void Camera::reset(const glm::vec3& startPosition, float startYaw, float startPitch)
{
    position = startPosition;
    yaw = startYaw;
    pitch = startPitch;
}

void Camera::addMouseDelta(float dx, float dy)
{
    yaw += dx * mouseSensitivity;
    pitch += dy * mouseSensitivity;

    pitch = std::clamp(pitch, -89.0f, 89.0f);
}

glm::vec3 Camera::front() const
{
    const float yawRad = glm::radians(yaw);
    const float pitchRad = glm::radians(pitch);

    return glm::normalize(glm::vec3(
        std::cos(yawRad) * std::cos(pitchRad),
        std::sin(pitchRad),
        std::sin(yawRad) * std::cos(pitchRad)));
}

glm::vec3 Camera::flatFront() const
{
    const glm::vec3 forward = front();
    const glm::vec3 flat(forward.x, 0.0f, forward.z);

    if (glm::length(flat) < 0.0001f)
        return glm::vec3(0.0f, 0.0f, -1.0f);

    return glm::normalize(flat);
}

glm::vec3 Camera::right() const
{
    return glm::normalize(glm::cross(front(), WORLD_UP));
}

glm::mat4 Camera::view() const
{
    return glm::lookAt(position, position + front(), WORLD_UP);
}

glm::mat4 Camera::projection(float aspectRatio) const
{
    return glm::perspective(glm::radians(fovDegrees), aspectRatio, 0.05f, 100.0f);
}

void Camera::clampToBounds(const glm::vec3& minBounds, const glm::vec3& maxBounds)
{
    position = glm::clamp(position, minBounds, maxBounds);
}
