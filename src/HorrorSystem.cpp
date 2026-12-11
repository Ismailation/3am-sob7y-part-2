#include "HorrorSystem.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#include <glm/gtc/matrix_transform.hpp>

namespace
{
// by7sb el masafa 3la el ard (X, Z) ben el player w el shebak
float distToWindow(const glm::vec3& playerPos, const Scene& scene)
{
    float wallX = -scene.floorSize.x * 0.5f;
    return glm::length(glm::vec2(playerPos.x - wallX, playerPos.z - scene.window.centerZ));
}
} // namespace

void HorrorSystem::toggle(int activeScene,
                          const glm::vec3& playerPos,
                          const glm::vec3& playerForward,
                          const Scene& scene)
{
    active = !active;
    justTeleported = false;
    justGlassCreepCue = false;

    if (active)
    {
        std::cout << "[Horror] Horror mode ENABLED\n";
        time = 0.0f;
        blend = 0.15f;
        dread = 0.0f;
        blackoutTimer = 0.12f;
        joltTimer = 0.25f;
        lightningFlash = 0.0f;
        m_teleportCooldown = 1.8f;
        m_stalkerStareTime = 0.0f;
        watcherCreep = 0.0f;
        watcherVisible = !scene.window.enabled || (distToWindow(playerPos, scene) >= settings.watcherHideDist);
        m_nextLightningTime = 5.5f;
        m_nextGlassCueTime = settings.watcherInitialSoundDelay;
        pickStalkerAnchor(activeScene, playerPos, playerForward, scene, false);
    }
    else
    {
        std::cout << "[Horror] Horror mode DISABLED\n";
        blend = 0.0f;
        time = 0.0f;
        dread = 0.0f;
        blackoutTimer = 0.0f;
        joltTimer = 0.0f;
        lightningFlash = 0.0f;
        m_teleportCooldown = 0.0f;
        m_stalkerStareTime = 0.0f;
        watcherCreep = 0.0f;
        watcherVisible = true;
        m_nextGlassCueTime = settings.watcherInitialSoundDelay;
    }
}

void HorrorSystem::onSceneChanged(int newScene,
                                  const glm::vec3& playerPos,
                                  const glm::vec3& playerForward,
                                  const Scene& scene)
{
    if (!active)
        return;

    m_teleportCooldown = 1.5f;
    m_stalkerStareTime = 0.0f;
    watcherCreep = 0.0f;
    watcherVisible = !scene.window.enabled || (distToWindow(playerPos, scene) >= settings.watcherHideDist);
    m_nextGlassCueTime = settings.watcherInitialSoundDelay;
    pickStalkerAnchor(newScene, playerPos, playerForward, scene, false);
}

void HorrorSystem::update(float deltaTime,
                          int activeScene,
                          const glm::vec3& playerPos,
                          const glm::vec3& playerForward,
                          const Scene& scene)
{
    justTeleported = false;
    justGlassCreepCue = false;

    if (!active)
    {
        blend = 0.0f;
        dread = 0.0f;
        return;
    }

    time += deltaTime;
    blend = std::min(1.0f, blend + deltaTime * 2.0f);

    if (blackoutTimer > 0.0f)
        blackoutTimer = std::max(0.0f, blackoutTimer - deltaTime);
    if (joltTimer > 0.0f)
        joltTimer = std::max(0.0f, joltTimer - deltaTime);
    if (m_teleportCooldown > 0.0f)
        m_teleportCooldown = std::max(0.0f, m_teleportCooldown - deltaTime);

    updateLightning(deltaTime);
    updateStalker(deltaTime, activeScene, playerPos, playerForward, scene);
    updateWindowWatcher(deltaTime, playerPos, scene);
}

void HorrorSystem::updateLightning(float dt)
{
    if (!settings.enableLightning)
    {
        lightningFlash = 0.0f;
        return;
    }

    // kol kam sanya by7sal flash bar2 saree3
    m_nextLightningTime -= dt;
    if (m_nextLightningTime <= 0.0f)
    {
        lightningFlash = 1.0f;
        m_nextLightningTime = 7.5f + 4.5f * (0.5f + 0.5f * std::sin(time * 2.31f));
    }

    if (lightningFlash > 0.0f)
        lightningFlash = std::max(0.0f, lightningFlash - dt * 5.5f);
}

void HorrorSystem::updateStalker(float dt,
                                 int activeScene,
                                 const glm::vec3& playerPos,
                                 const glm::vec3& playerForward,
                                 const Scene& scene)
{
    if (scene.stalkerAnchors.empty())
    {
        dread = 0.0f;
        return;
    }

    int idx = std::clamp(activeScene, 0, 1);
    int anchorCount = (int)scene.stalkerAnchors.size();
    if (m_anchorIndex[idx] < 0 || m_anchorIndex[idx] >= anchorCount)
        pickStalkerAnchor(idx, playerPos, playerForward, scene, false);

    stalkerPos = scene.stalkerAnchors[m_anchorIndex[idx]];

    // el stalker dayman bases le nos el oda
    glm::vec3 toCenter(-stalkerPos.x, 0.0f, -stalkerPos.z);
    if (glm::length(toCenter) > 0.001f)
        stalkerYawDeg = glm::degrees(std::atan2(toCenter.x, toCenter.z));

    glm::vec3 diff(playerPos.x - stalkerPos.x, 0.0f, playerPos.z - stalkerPos.z);
    float dist = glm::length(diff);
    dread = glm::clamp((5.2f - dist) / 2.6f, 0.0f, 1.0f);

    // shof el player bases direct lel stalker wala la2
    if (dist > 0.01f && dist < 5.0f)
    {
        glm::vec3 toStalker = glm::normalize(glm::vec3(stalkerPos.x - playerPos.x, 0.0f, stalkerPos.z - playerPos.z));
        if (glm::dot(playerForward, toStalker) > 0.86f)
            m_stalkerStareTime += dt;
        else
            m_stalkerStareTime = std::max(0.0f, m_stalkerStareTime - dt * 1.5f);
    }
    else
    {
        m_stalkerStareTime = 0.0f;
    }

    // y-teleport law el player orab meno aw baselo keteer
    bool tooClose = (dist < settings.stalkerTeleportDist);
    bool staredLong = (m_stalkerStareTime > settings.stalkerStareTime && dist < 4.5f);
    if ((tooClose || staredLong) && m_teleportCooldown <= 0.0f)
    {
        pickStalkerAnchor(idx, playerPos, playerForward, scene, true);
        blackoutTimer = 0.16f;
        joltTimer = 0.28f;
        m_teleportCooldown = 2.2f;
        m_stalkerStareTime = 0.0f;
        justTeleported = true;
        std::cout << "[Horror] Stalker teleported!\n";
    }
}

void HorrorSystem::updateWindowWatcher(float dt,
                                       const glm::vec3& playerPos,
                                       const Scene& scene)
{
    if (!scene.window.enabled)
        return;

    float winDist = distToWindow(playerPos, scene);

    // law orabt mn el shebak el wa7sh by5tefy, w byerga3 lma teb3ed
    if (watcherVisible)
    {
        if (winDist < settings.watcherHideDist)
        {
            watcherVisible = false;
            watcherCreep = 0.0f;
            std::cout << "[Horror] Window Watcher disappeared!\n";
        }
        else
        {
            watcherCreep = std::min(1.0f, watcherCreep + dt * 0.08f);
        }
    }
    else if (winDist > settings.watcherReappearDist)
    {
        watcherVisible = true;
        watcherCreep = 0.0f;
    }

    // el shebak 3la el 7eta el shmal (-X), fa X >= 0 dah el nos el b3eed mn el oda
    bool inFartherHalf = (playerPos.x >= 0.0f);
    if (watcherVisible && inFartherHalf)
    {
        m_nextGlassCueTime -= dt;
        if (m_nextGlassCueTime <= 0.0f)
        {
            justGlassCreepCue = true;
            m_nextGlassCueTime = settings.watcherSoundMinGap +
                                 settings.watcherSoundExtraGap * (0.5f + 0.5f * std::sin(time * 1.73f));
        }
    }
    else
    {
        // f el nos el oreyeb yeb2a saket 5ales
        m_nextGlassCueTime = settings.watcherInitialSoundDelay;
    }
}

void HorrorSystem::pickStalkerAnchor(int sceneIndex,
                                     const glm::vec3& playerPos,
                                     const glm::vec3& playerForward,
                                     const Scene& scene,
                                     bool preferBehind)
{
    if (scene.stalkerAnchors.empty())
        return;

    int idx = std::clamp(sceneIndex, 0, 1);
    int current = m_anchorIndex[idx];
    int count = (int)scene.stalkerAnchors.size();

    int bestIndex = 0;
    float bestScore = -1e9f;

    // bne5tar ab3ad makan (w yefdal wara dahr el player lma y-teleport)
    for (int i = 0; i < count; i++)
    {
        if (i == current && count > 1)
            continue;

        glm::vec3 spot = scene.stalkerAnchors[i];
        glm::vec3 diff(spot.x - playerPos.x, 0.0f, spot.z - playerPos.z);
        float dist = glm::length(diff);
        if (dist < 0.01f)
            continue;

        float score = dist;
        if (dist < 3.3f)
            score -= 6.0f;

        if (preferBehind)
        {
            float frontDot = glm::dot(playerForward, diff / dist);
            score -= frontDot * 3.5f;
        }

        if (score > bestScore)
        {
            bestScore = score;
            bestIndex = i;
        }
    }

    m_anchorIndex[idx] = bestIndex;
    stalkerPos = scene.stalkerAnchors[bestIndex];
    glm::vec3 toCenter(-stalkerPos.x, 0.0f, -stalkerPos.z);
    if (glm::length(toCenter) > 0.001f)
        stalkerYawDeg = glm::degrees(std::atan2(toCenter.x, toCenter.z));
}

glm::vec3 HorrorSystem::cameraShakeOffset(bool isCutawayView) const
{
    if (blend <= 0.001f)
        return glm::vec3(0.0f);

    // ra3shet el camera btzed kol ma t2rb mn el stalker
    float baseAmp = (0.012f + 0.026f * dread) * blend;
    float joltAmp = (joltTimer > 0.0f) ? (0.085f * (joltTimer / 0.28f)) : 0.0f;
    float amp = (baseAmp + joltAmp) * (isCutawayView ? 0.55f : 1.0f);

    float sx = std::sin(time * 23.0f) * 0.6f + std::sin(time * 37.3f) * 0.4f;
    float sy = std::cos(time * 19.7f) * 0.6f + std::sin(time * 43.1f) * 0.4f;
    float sz = std::sin(time * 29.1f) * 0.5f;
    return glm::vec3(sx, sy, sz) * amp;
}

float HorrorSystem::cameraRollRadians(bool isCutawayView) const
{
    if (blend <= 0.001f || isCutawayView)
        return 0.0f;

    float slowTilt = (2.4f + 1.8f * dread) * std::sin(time * 0.85f);
    float joltDeg = (joltTimer > 0.0f)
                        ? (4.5f * (joltTimer / 0.28f) * std::sin(time * 52.0f))
                        : 0.0f;
    return glm::radians((slowTilt + joltDeg) * blend);
}

HorrorLights HorrorSystem::computeLights(const glm::vec3& baseDirColor,
                                         const glm::vec3& baseAmbient,
                                         const glm::vec3& basePointColor,
                                         const glm::vec3& baseSpotDir,
                                         const glm::vec3& baseSpotColor,
                                         bool isCutawayView) const
{
    HorrorLights out;
    out.dirColor = baseDirColor;
    out.ambientColor = baseAmbient;
    out.pointColor = basePointColor;
    out.spotDir = baseSpotDir;
    out.spotColor = baseSpotColor;
    out.clearColor = glm::vec3(0.055f, 0.06f, 0.07f);
    out.fogColor = settings.fogColor;
    out.fogDensity = 0.0f;

    if (blend <= 0.001f)
        return out;

    float b = blend;

    // 1) el noor el 3am bydalem w yeb2a azra2 zay noor el amar (+ flash el bar2)
    glm::vec3 horrorDir = glm::vec3(0.11f, 0.13f, 0.20f) + glm::vec3(0.90f, 0.95f, 1.15f) * lightningFlash;
    glm::vec3 horrorAmbient = glm::vec3(0.028f, 0.025f, 0.038f) + glm::vec3(0.14f, 0.16f, 0.22f) * lightningFlash;
    out.dirColor = glm::mix(baseDirColor, horrorDir, b);
    out.ambientColor = glm::mix(baseAmbient, horrorAmbient, b);

    // 2) el point light (el lamba) bt3ml flicker (3adel enableLightFlicker mn HorrorSettings)
    float flicker = 1.0f;
    if (settings.enableLightFlicker)
    {
        float wave = 0.65f +
                     0.22f * std::sin(time * 13.7f) +
                     0.18f * std::sin(time * 29.3f + 1.1f) +
                     0.15f * std::cos(time * 47.1f);
        flicker = glm::clamp(wave, 0.08f, 1.35f);
        if (std::sin(time * 5.7f) > 0.93f)
            flicker *= 0.12f; // el lamba btfsl sanya faga2a
    }
    glm::vec3 horrorPoint = basePointColor * glm::vec3(1.15f, 0.34f, 0.20f) * flicker;
    out.pointColor = glm::mix(basePointColor, horrorPoint, b);

    // 3) el spotlight bylef f el oda w lonoh byet8ayar ben azra2 w a7mar
    if (settings.enableSpotlightSweep)
    {
        float sweepSpeed = 0.85f + 0.55f * dread;
        glm::vec3 offset(0.45f * std::sin(time * sweepSpeed),
                         0.0f,
                         0.45f * std::cos(time * sweepSpeed * 0.77f));
        out.spotDir = glm::normalize(glm::mix(baseSpotDir, glm::normalize(baseSpotDir + offset), b));
    }

    float redPulse = 0.5f + 0.5f * std::sin(time * (1.4f + dread * 1.6f));
    float spotFlicker = settings.enableLightFlicker ? (0.72f + 0.28f * std::sin(time * 19.3f)) : 1.0f;
    glm::vec3 spotTint = glm::mix(glm::vec3(0.55f, 0.75f, 1.15f),
                                  glm::vec3(2.20f, 0.22f, 0.20f),
                                  redPulse);
    glm::vec3 horrorSpot = (glm::length(baseSpotColor) > 0.001f)
                               ? (spotTint * spotFlicker * 1.35f)
                               : glm::vec3(0.0f);
    out.spotColor = glm::mix(baseSpotColor, horrorSpot, b);

    // 4) el noor bytfy lahza lma el stalker y-teleport
    if (blackoutTimer > 0.0f)
    {
        out.pointColor *= 0.05f;
        out.spotColor *= 0.05f;
        out.dirColor *= 0.25f;
    }

    // 5) el fog (el dabab) - 3adel enableFog aw fogDensity f HorrorSettings
    out.fogColor = settings.fogColor + glm::vec3(0.06f, 0.07f, 0.10f) * lightningFlash;
    if (settings.enableFog)
        out.fogDensity = (isCutawayView ? settings.fogDensityCutaway : settings.fogDensity) * b;
    else
        out.fogDensity = 0.0f;

    out.clearColor = glm::mix(glm::vec3(0.055f, 0.06f, 0.07f), out.fogColor, b);
    return out;
}

void HorrorSystem::applyObjectTransform(const std::string& objectName,
                                        glm::mat4& model,
                                        glm::vec3& tint) const
{
    if (blend <= 0.001f)
        return;

    float b = blend;

    // 7araket el 3afsh el makhfeya f el horror mode (law 3ayez tzawed 7aga, 7ot else if b esm el object)
    if (objectName == "Chandelier")
    {
        model = glm::rotate(model, glm::radians(10.0f * std::sin(time * 1.35f) * b), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::rotate(model, glm::radians(7.0f * std::cos(time * 1.05f) * b), glm::vec3(0.0f, 0.0f, 1.0f));
    }
    else if (objectName == "Wall Clock")
    {
        float twitch = (11.0f * std::sin(time * 2.1f) + 4.5f * std::sin(time * 17.0f)) * b;
        model = glm::rotate(model, glm::radians(twitch), glm::vec3(0.0f, 0.0f, 1.0f));
        float pulse = 0.5f + 0.5f * std::sin(time * 3.0f);
        tint = glm::mix(glm::vec3(1.0f), glm::vec3(1.0f, 0.45f, 0.45f), pulse * 0.65f * b);
    }
    else if (objectName == "Television")
    {
        float jitter = 0.015f * std::sin(time * 31.0f) * b;
        model = glm::translate(model, glm::vec3(jitter, 0.0f, 0.0f));
        float pulse = 0.5f + 0.5f * std::sin(time * 24.0f);
        tint = glm::mix(glm::vec3(0.55f, 0.70f, 1.15f), glm::vec3(1.10f, 0.38f, 0.40f), pulse);
    }
    else if (objectName == "Armchair")
    {
        model = glm::rotate(model, glm::radians(18.0f * std::sin(time * 0.65f) * b), glm::vec3(0.0f, 1.0f, 0.0f));
    }
    else if (objectName == "Oil Lamp")
    {
        float hover = (0.09f + 0.05f * std::sin(time * 1.8f)) * b;
        model = glm::translate(model, glm::vec3(0.0f, hover, 0.0f));
        model = glm::rotate(model, glm::radians(time * 38.0f * b), glm::vec3(0.0f, 1.0f, 0.0f));
    }
    else if (objectName == "Grandfather Clock")
    {
        model = glm::rotate(model, glm::radians(4.5f * std::sin(time * 1.1f) * b), glm::vec3(0.0f, 0.0f, 1.0f));
        float pulse = 0.5f + 0.5f * std::sin(time * 2.2f);
        tint = glm::mix(glm::vec3(1.0f), glm::vec3(1.0f, 0.42f, 0.42f), pulse * 0.55f * b);
    }
    else if (objectName == "Wall Mirror")
    {
        float tilt = 7.5f * std::sin(time * 0.9f) * b;
        float shiver = 0.008f * std::sin(time * 27.0f) * b;
        model = glm::translate(model, glm::vec3(shiver, 0.0f, 0.04f * b));
        model = glm::rotate(model, glm::radians(tilt), glm::vec3(0.0f, 0.0f, 1.0f));
    }
    else if (objectName == "Desk Chair")
    {
        model = glm::rotate(model, glm::radians(time * 32.0f * b), glm::vec3(0.0f, 1.0f, 0.0f));
    }
    else if (objectName == "Bedside Lantern" || objectName == "Ceramic Vase")
    {
        float phase = (objectName == "Ceramic Vase") ? 1.7f : 0.0f;
        float hover = (0.11f + 0.055f * std::sin(time * 1.6f + phase)) * b;
        model = glm::translate(model, glm::vec3(0.0f, hover, 0.0f));
        model = glm::rotate(model, glm::radians(time * 28.0f * b), glm::vec3(0.0f, 1.0f, 0.0f));
    }
}
