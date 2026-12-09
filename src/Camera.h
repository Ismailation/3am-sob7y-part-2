#pragma once

#include <glm/glm.hpp>

class Camera
{
public:
    glm::vec3 position = glm::vec3(0.0f);
    float yaw = -90.0f;
    float pitch = 0.0f;

    float moveSpeed = 3.2f;
    float turnSpeed = 90.0f;
    float mouseSensitivity = 0.08f;
    float fovDegrees = 60.0f;

    void reset(const glm::vec3& startPosition, float startYaw, float startPitch);
    void addMouseDelta(float dx, float dy);
    void addTurnDelta(float dYaw, float dPitch);

    glm::vec3 front() const;
    glm::vec3 flatFront() const;
    glm::vec3 right() const;
    glm::vec3 flatRight() const;

    glm::mat4 view() const;
    glm::mat4 viewLookingAt(const glm::vec3& target) const;
    glm::mat4 projection(float aspectRatio) const;

    void clampToBounds(const glm::vec3& minBounds, const glm::vec3& maxBounds);
};
