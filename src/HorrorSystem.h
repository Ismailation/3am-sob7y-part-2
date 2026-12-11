#pragma once

#include <string>

#include <glm/glm.hpp>

#include "Scene.h"

// =========================================================================
// SETTINGS EL HORROR MODE - 3adel ay 7aga mn hena b sohola
// =========================================================================
struct HorrorSettings
{
    // --- el fog (el dabab) ---
    bool enableFog = true;               // 5aleeh false law 3ayez tsheel el fog 5ales
    float fogDensity = 0.145f;           // kethafet el fog gowa el oda
    float fogDensityCutaway = 0.028f;    // kethafet el fog f Top / Front / Side views
    glm::vec3 fogColor = glm::vec3(0.018f, 0.016f, 0.026f);

    // --- el anwar (flickering lights w lightning) ---
    bool enableLightFlicker = true;      // 5aleeh false law 3ayez el noor yeb2a sabet
    bool enableSpotlightSweep = true;    // 5aleeh false law 3ayez el spotlight mayet7rksh
    bool enableLightning = true;         // el bar2 elly barra el shebak

    // --- el Stalker (el wa7sh elly gowa el oda) ---
    float stalkerTeleportDist = 2.75f;   // by-teleport law orabt meno a2al mn keda
    float stalkerStareTime = 1.75f;      // aw law basetlo keteer mn oreyeb

    // --- el Window Watcher (el wa7sh elly barra el shebak) ---
    float watcherHideDist = 3.2f;        // by5tefy lma t2rb mn el shebak
    float watcherReappearDist = 4.2f;    // byerga3 lma teb3ed 3n el shebak
    float watcherInitialSoundDelay = 1.4f;
    float watcherSoundMinGap = 4.2f;     // a2al wa2t ben aswat el azaz f el nos el b3eed
    float watcherSoundExtraGap = 2.3f;
};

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
    HorrorSettings settings;

    bool active = false;
    float blend = 0.0f;          // 0 = 3ady, 1 = horror mode kamel
    float time = 0.0f;
    float dread = 0.0f;          // kol ma t2rb mn el stalker el ra3sha btzid
    float blackoutTimer = 0.0f;  // el noor bytfy lahza lma el stalker y-teleport
    float joltTimer = 0.0f;      // hazza sare3a lel camera
    float lightningFlash = 0.0f;

    // makan el stalker w 7alet el wa7sh elly barra el shebak
    glm::vec3 stalkerPos = glm::vec3(0.0f);
    float stalkerYawDeg = 0.0f;
    float watcherCreep = 0.0f;
    bool watcherVisible = true;

    // flags bt-triger el aswat f main.cpp lma 7aga te7sal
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

    // 7araket el 3afsh elly bt7sal lo7dha f el horror mode
    void applyObjectTransform(const std::string& objectName,
                              glm::mat4& model,
                              glm::vec3& tint) const;

private:
    void updateLightning(float dt);
    void updateStalker(float dt,
                       int activeScene,
                       const glm::vec3& playerPos,
                       const glm::vec3& playerForward,
                       const Scene& scene);
    void updateWindowWatcher(float dt,
                             const glm::vec3& playerPos,
                             const Scene& scene);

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
