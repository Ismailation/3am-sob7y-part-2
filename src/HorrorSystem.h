#pragma once

#include <string>

#include <glm/glm.hpp>

#include "Scene.h"

struct HorrorLights
{
    glm::vec3 dirColor = glm::vec3(1.0f);
    glm::vec3 ambientColor = glm::vec3(0.12f);
    glm::vec3 pointColor = glm::vec3(1.0f);
    glm::vec3 spotDir = glm::vec3(0.0f, -1.0f, 0.0f);
    glm::vec3 spotColor = glm::vec3(1.0f);
    glm::vec3 clearColor = glm::vec3(0.055f, 0.06f, 0.07f);
    glm::vec3 fogColor = glm::vec3(0.02f, 0.02f, 0.03f);
    float fogDensity = 0.0f;
};

class HorrorSystem
{
public:
    bool active = false;
    float blend = 0.0f;
    float time = 0.0f;
    float dread = 0.0f;
    float blackoutTimer = 0.0f;
    float joltTimer = 0.0f;
    float lightningFlash = 0.0f;

    glm::vec3 stalkerPos = glm::vec3(0.0f);
    float stalkerYawDeg = 0.0f;
    float watcherCreep = 0.0f;
    bool watcherVisible = true;

    // One-frame event flags consumed by AudioSystem in main.cpp.
    bool justTeleported = false;
    bool justGlassCreepCue = false;

    void toggle(int activeScene,
                const glm::vec3& playerPos,
                const glm::vec3& playerForward,
                const Scene& scene);

    void onSceneChanged(int newScene,
                        const glm::vec3& playerPos,
                        const glm::vec3& playerForward,
                        const Scene& scene);

    void update(float deltaTime,
                int activeScene,
                const glm::vec3& playerPos,
                const glm::vec3& playerForward,
                const Scene& scene);

    glm::vec3 cameraShakeOffset(bool isCutawayView) const;
    float cameraRollRadians(bool isCutawayView) const;

    HorrorLights computeLights(const glm::vec3& baseDirColor,
                               const glm::vec3& baseAmbient,
                               const glm::vec3& basePointColor,
                               const glm::vec3& baseSpotDir,
                               const glm::vec3& baseSpotColor,
                               bool isCutawayView) const;

    void applyObjectTransform(const std::string& objectName,
                              glm::mat4& model,
                              glm::vec3& tint) const;

private:
    void pickStalkerAnchor(int sceneIndex,
                           const glm::vec3& playerPos,
                           const glm::vec3& playerForward,
                           const Scene& scene,
                           bool preferBehind);

    int m_anchorIndex[2] = {-1, -1};
    float m_teleportCooldown = 0.0f;
    float m_stalkerStareTime = 0.0f;
    float m_nextLightningTime = 6.5f;
    float m_nextGlassCueTime = 1.4f;
};
