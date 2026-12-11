#include "SceneRuntime.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#include <glm/gtc/matrix_transform.hpp>

#include "Primitives.h"

namespace fs = std::filesystem;

namespace
{
Mesh makeTintedQuad(const std::shared_ptr<Texture>& texture,
                    const glm::vec3& tint,
                    float opacity,
                    MaterialMode mode)
{
    std::vector<Vertex> vertices = {
        {{-0.5f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}},
        {{ 0.5f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}},
        {{ 0.5f,  0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
        {{-0.5f,  0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}},
    };
    std::vector<unsigned int> indices = {0, 1, 2, 0, 2, 3};
    const float cutoff = (mode == MaterialMode::Glass) ? 0.01f : 0.25f;
    return Mesh(std::move(vertices), std::move(indices), texture, nullptr, tint, opacity, mode, cutoff, false);
}

glm::mat4 makeGroundedMonsterMatrix(const Model& model,
                                    const glm::vec3& worldPos,
                                    float yawDeg,
                                    float targetHeight,
                                    float leanZDeg = 0.0f)
{
    const glm::vec3 mn = model.boundsMin();
    const glm::vec3 mx = model.boundsMax();
    const float rawHeight = (std::max)(mx.y - mn.y, 0.001f);
    const float scale = targetHeight / rawHeight;
    const glm::vec3 centerOffset((mn.x + mx.x) * 0.5f, mn.y, (mn.z + mx.z) * 0.5f);

    glm::mat4 m(1.0f);
    m = glm::translate(m, worldPos);
    m = glm::rotate(m, glm::radians(yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    if (std::abs(leanZDeg) > 0.001f)
        m = glm::rotate(m, glm::radians(leanZDeg), glm::vec3(1.0f, 0.0f, 0.0f));
    m = glm::scale(m, glm::vec3(scale));
    m = glm::translate(m, -centerOffset);
    return m;
}
} // namespace

SceneRuntime::SceneRuntime(const Scene& scene, const fs::path& assetRoot)
    : m_scene(scene)
{
    m_floorTexture = Texture::getOrLoad((assetRoot / "textures" / scene.floorTexture).string(), true);
    m_wallTexture = Texture::getOrLoad((assetRoot / "textures" / scene.wallTexture).string(), true);

    m_floorMesh = Primitives::makeFloor(m_floorTexture);
    m_wallMesh = Primitives::makeWall(m_wallTexture);
    m_frameMesh = makeTintedQuad(m_floorTexture, glm::vec3(0.30f, 0.22f, 0.16f), 1.0f, MaterialMode::Opaque);
    m_glassMesh = makeTintedQuad(Texture::getWhite(), glm::vec3(0.68f, 0.78f, 0.88f), 0.18f, MaterialMode::Glass);
    m_nightBackdropMesh = makeTintedQuad(Texture::getWhite(), glm::vec3(0.015f, 0.020f, 0.045f), 1.0f, MaterialMode::Opaque);

    m_models.reserve(scene.objects.size());
    for (const SceneObject& object : scene.objects)
    {
        const fs::path modelPath = assetRoot / "models" / scene.folder / object.modelFile;
        auto model = std::make_unique<Model>(modelPath.string());

        std::cout << "  [" << scene.name << "] "
                  << object.name << " <- " << modelPath.filename().string()
                  << " (" << model->meshCount() << " meshes)\n";

        m_models.push_back(std::move(model));
    }

    auto loadHorrorModel = [&](const std::string& relPath, const char* label) -> std::unique_ptr<Model>
    {
        if (relPath.empty())
            return nullptr;
        const fs::path fullPath = assetRoot / relPath;
        auto model = std::make_unique<Model>(fullPath.string());
        std::cout << "  [" << scene.name << "] Horror " << label
                  << " <- " << fullPath.filename().string()
                  << " (" << model->meshCount() << " meshes)\n";
        return model;
    };

    m_stalkerModel = loadHorrorModel(scene.stalkerModel, "Stalker");
    m_windowWatcherModel = loadHorrorModel(scene.windowWatcherModel, "WindowWatcher");
    m_cutawayMonsterModel = loadHorrorModel(scene.cutawayMonsterModel, "CutawayMonster");

    auto loadAnim = [&](const std::string& relPath) -> std::unique_ptr<SkeletalAnimator>
    {
        if (relPath.empty())
            return nullptr;
        const fs::path fullPath = assetRoot / relPath;
        if (!fs::exists(fullPath))
            return nullptr;
        return std::make_unique<SkeletalAnimator>(fullPath.string());
    };

    m_stalkerAnim = loadAnim(scene.stalkerAnim);
    m_windowWatcherAnim = loadAnim(scene.windowWatcherAnim);
    m_cutawayMonsterAnim = loadAnim(scene.cutawayMonsterAnim);

    // ta7meel ay extraMonsters zawedthom f Scene.cpp
    for (const ExtraMonster& em : scene.extraMonsters)
    {
        if (em.modelFile.empty())
            continue;
        LoadedExtraMonster loaded;
        loaded.info = em;
        loaded.model = loadHorrorModel(em.modelFile, em.name.c_str());
        loaded.anim = loadAnim(em.animFile);
        m_extraMonsters.push_back(std::move(loaded));
    }
}

void SceneRuntime::drawLeftWallWithWindow(Shader& shader,
                                          float width,
                                          float depth,
                                          float height,
                                          const HorrorSystem& horror) const
{
    const float wallX = -width * 0.5f;
    const float halfD = depth * 0.5f;
    const float z0 = m_scene.window.centerZ - m_scene.window.width * 0.5f;
    const float z1 = m_scene.window.centerZ + m_scene.window.width * 0.5f;
    const float y0 = m_scene.window.bottomY;
    const float y1 = m_scene.window.bottomY + m_scene.window.height;
    const glm::vec3 white(1.0f);
    const glm::mat4 identity(1.0f);

    auto drawLeftPanel = [&](const Mesh& mesh, float xPos, float zMin, float zMax, float yMin, float yMax, const glm::vec3& tint)
    {
        const float segW = zMax - zMin;
        const float segH = yMax - yMin;
        if (segW <= 0.001f || segH <= 0.001f)
            return;

        const glm::mat4 mat =
            glm::translate(identity, glm::vec3(xPos, (yMin + yMax) * 0.5f, (zMin + zMax) * 0.5f)) *
            glm::rotate(identity, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
            glm::scale(identity, glm::vec3(segW, segH, 1.0f));
        mesh.draw(shader, mat, glm::vec2(segW / 2.5f, segH / 2.5f), tint);
    };

    // Four seamless wall panels surrounding the rectangular window opening.
    drawLeftPanel(m_wallMesh, wallX, -halfD, z0, 0.0f, height, white);
    drawLeftPanel(m_wallMesh, wallX, z1, halfD, 0.0f, height, white);
    drawLeftPanel(m_wallMesh, wallX, z0, z1, 0.0f, y0, white);
    drawLeftPanel(m_wallMesh, wallX, z0, z1, y1, height, white);

    // Dark night-sky enclosure outside the window so peering out shows moody darkness.
    const float extX = wallX - 2.4f;
    const float skyBoost = 1.0f + 4.0f * horror.lightningFlash;
    const glm::vec3 skyTint = glm::vec3(0.018f, 0.024f, 0.055f) * skyBoost;
    drawLeftPanel(m_nightBackdropMesh, extX, z0 - 2.0f, z1 + 2.0f, -0.5f, height + 0.8f, skyTint);

    // Side/top/bottom dark return panels outside the window cutout.
    const glm::mat4 backExt =
        glm::translate(identity, glm::vec3((wallX + extX) * 0.5f, height * 0.5f, z0 - 1.8f)) *
        glm::scale(identity, glm::vec3(wallX - extX, height + 1.0f, 1.0f));
    m_nightBackdropMesh.draw(shader, backExt, glm::vec2(1.0f), skyTint);

    const glm::mat4 frontExt =
        glm::translate(identity, glm::vec3((wallX + extX) * 0.5f, height * 0.5f, z1 + 1.8f)) *
        glm::rotate(identity, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
        glm::scale(identity, glm::vec3(wallX - extX, height + 1.0f, 1.0f));
    m_nightBackdropMesh.draw(shader, frontExt, glm::vec2(1.0f), skyTint);

    // Wooden window frame & center cross-mullions.
    const float frameX = wallX + 0.015f;
    const float bar = 0.07f;
    const float mullion = 0.035f;
    const glm::vec3 woodTint(-1.0f);
    drawLeftPanel(m_frameMesh, frameX, z0 - bar, z1 + bar, y0 - bar, y0, woodTint);
    drawLeftPanel(m_frameMesh, frameX, z0 - bar, z1 + bar, y1, y1 + bar, woodTint);
    drawLeftPanel(m_frameMesh, frameX, z0 - bar, z0, y0, y1, woodTint);
    drawLeftPanel(m_frameMesh, frameX, z1, z1 + bar, y0, y1, woodTint);
    drawLeftPanel(m_frameMesh, frameX, m_scene.window.centerZ - mullion * 0.5f,
                  m_scene.window.centerZ + mullion * 0.5f, y0, y1, woodTint);
    drawLeftPanel(m_frameMesh, frameX, z0, z1,
                  (y0 + y1) * 0.5f - mullion * 0.5f, (y0 + y1) * 0.5f + mullion * 0.5f, woodTint);

    // el wa7sh elly barra el shebak (byban f el horror mode tol ma enta b3eed 3n el shebak)
    if (horror.active && horror.watcherVisible && m_windowWatcherModel)
    {
        float watcherX = wallX - 0.72f + 0.34f * horror.watcherCreep;
        float watcherY = 0.25f;
        float watcherZ = m_scene.window.centerZ + 0.08f * std::sin(horror.time * 0.65f);

        bool hasAnim = m_windowWatcherAnim && m_windowWatcherAnim->valid();
        float watcherYaw = hasAnim
                               ? glm::degrees(std::atan2(-watcherX, -watcherZ))
                               : glm::degrees(std::atan2(watcherZ, -watcherX));
        glm::mat4 watcherMat = makeGroundedMonsterMatrix(
            *m_windowWatcherModel,
            glm::vec3(watcherX, watcherY, watcherZ),
            watcherYaw,
            1.85f);

        const std::vector<glm::mat4>* bones = nullptr;
        if (hasAnim)
        {
            m_windowWatcherAnim->evaluate(*m_windowWatcherModel, horror.time, m_boneCache);
            bones = &m_boneCache;
        }

        glm::vec3 watcherTint = glm::vec3(1.15f, 1.15f, 1.25f) * (1.0f + 0.8f * horror.lightningFlash);
        m_windowWatcherModel->draw(shader, watcherMat, watcherTint, bones);
    }

    // Translucent windowpane glass drawn last (with depth writes off) so the Watcher shows through.
    glDepthMask(GL_FALSE);
    drawLeftPanel(m_glassMesh, wallX + 0.008f, z0, z1, y0, y1, glm::vec3(-1.0f));
    glDepthMask(GL_TRUE);
}

void SceneRuntime::draw(Shader& shader,
                        const HorrorSystem& horror,
                        const glm::vec3& playerPos,
                        bool hideCeiling,
                        bool hideFrontWall,
                        bool hideRightWall) const
{
    const float width = m_scene.floorSize.x;
    const float depth = m_scene.floorSize.y;
    const float height = m_scene.wallHeight;

    const glm::mat4 identity(1.0f);
    const glm::vec3 white(1.0f);

    // Floor.
    const glm::mat4 floorModel = glm::scale(identity, glm::vec3(width, 1.0f, depth));
    m_floorMesh.draw(shader, floorModel, glm::vec2(width / 2.5f, depth / 2.5f), white);

    // Back wall (normal +Z, faces into the room).
    const glm::mat4 backWall =
        glm::translate(identity, glm::vec3(0.0f, height * 0.5f, -depth * 0.5f)) *
        glm::scale(identity, glm::vec3(width, height, 1.0f));
    m_wallMesh.draw(shader, backWall, glm::vec2(width / 2.5f, height / 2.5f), white);

    // Front wall (normal -Z).
    if (!hideFrontWall)
    {
        const glm::mat4 frontWall =
            glm::translate(identity, glm::vec3(0.0f, height * 0.5f, depth * 0.5f)) *
            glm::rotate(identity, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
            glm::scale(identity, glm::vec3(width, height, 1.0f));
        m_wallMesh.draw(shader, frontWall, glm::vec2(width / 2.5f, height / 2.5f), white);
    }

    // Left wall (with optional real window cutout + Watcher).
    if (m_scene.window.enabled)
    {
        drawLeftWallWithWindow(shader, width, depth, height, horror);
    }
    else
    {
        const glm::mat4 leftWall =
            glm::translate(identity, glm::vec3(-width * 0.5f, height * 0.5f, 0.0f)) *
            glm::rotate(identity, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
            glm::scale(identity, glm::vec3(depth, height, 1.0f));
        m_wallMesh.draw(shader, leftWall, glm::vec2(depth / 2.5f, height / 2.5f), white);
    }

    // Right wall (normal -X).
    if (!hideRightWall)
    {
        const glm::mat4 rightWall =
            glm::translate(identity, glm::vec3(width * 0.5f, height * 0.5f, 0.0f)) *
            glm::rotate(identity, glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
            glm::scale(identity, glm::vec3(depth, height, 1.0f));
        m_wallMesh.draw(shader, rightWall, glm::vec2(depth / 2.5f, height / 2.5f), white);
    }

    // Ceiling (normal -Y, faces down into the room).
    if (!hideCeiling)
    {
        const glm::mat4 ceiling =
            glm::translate(identity, glm::vec3(0.0f, height, 0.0f)) *
            glm::rotate(identity, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f)) *
            glm::scale(identity, glm::vec3(width, depth, 1.0f));
        m_wallMesh.draw(shader, ceiling, glm::vec2(width / 2.5f, depth / 2.5f), white);
    }

    // Room furniture + player-triggered or autonomous horror animations.
    for (std::size_t i = 0; i < m_models.size(); ++i)
    {
        glm::mat4 model = m_scene.objects[i].transform.matrix();
        glm::vec3 tint(-1.0f);

        if ((int)i == animObject)
        {
            float t = animTime;
            int type = m_scene.objects[i].animType;

            if (type == 1) // float up and spin
            {
                model = glm::translate(model, glm::vec3(0.0f, 0.3f * std::sin(t * 1.57f), 0.0f));
                model = glm::rotate(model, glm::radians(t * 180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            }
            else if (type == 2) // shake and turn red
            {
                model = glm::rotate(model, glm::radians(8.0f * std::sin(t * 20.0f)), glm::vec3(0.0f, 0.0f, 1.0f));
                tint = glm::vec3(1.0f, 0.3f, 0.3f);
            }
            else if (type == 3) // grow/shrink and turn blue
            {
                float s = 1.0f + 0.2f * std::sin(t * 6.28f);
                model = glm::scale(model, glm::vec3(s));
                tint = glm::vec3(0.4f, 0.6f, 1.0f);
            }
            else if (type == 4) // slide forward and turn
            {
                model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.4f * std::sin(t * 1.57f)));
                model = glm::rotate(model, glm::radians(30.0f * std::sin(t * 1.57f)), glm::vec3(0.0f, 1.0f, 0.0f));
            }
        }
        else if (horror.active)
        {
            horror.applyObjectTransform(m_scene.objects[i].name, model, tint);
        }

        m_models[i]->draw(shader, model, tint);
    }

    // el Stalker elly gowa el oda (by-teleport lma t2rb meno)
    if (horror.active && m_stalkerModel)
    {
        float targetHeight = (m_scene.folder == "living_room") ? 2.22f : 2.02f;
        const std::vector<glm::mat4>* bones = nullptr;
        if (m_stalkerAnim && m_stalkerAnim->valid())
        {
            m_stalkerAnim->evaluate(*m_stalkerModel, horror.time, m_boneCache);
            bones = &m_boneCache;
        }
        glm::mat4 stalkerMat = makeGroundedMonsterMatrix(
            *m_stalkerModel,
            horror.stalkerPos,
            horror.stalkerYawDeg,
            targetHeight);
        m_stalkerModel->draw(shader, stalkerMat, glm::vec3(-1.0f), bones);
    }

    // el wa7sh elly fo2 el sa2f / barra el 7eta (byban f Top/Front/Side views bas)
    bool isCutawayView = hideCeiling || hideFrontWall || hideRightWall;
    if (horror.active && isCutawayView && m_cutawayMonsterModel)
    {
        glm::vec3 pos(0.0f);
        float yaw = 0.0f;
        bool hasAnim = m_cutawayMonsterAnim && m_cutawayMonsterAnim->valid();

        if (hideCeiling)
        {
            // Top view: bytemasha barra el 7eta el waraneya
            float patrolX = (width * 0.24f) * std::sin(horror.time * 0.65f);
            pos = glm::vec3(patrolX, 0.0f, -depth * 0.5f - 1.35f);
            glm::vec2 toCenter(-pos.x, -pos.z);
            if (glm::length(toCenter) > 0.05f)
                yaw = hasAnim ? glm::degrees(std::atan2(toCenter.x, toCenter.y))
                              : glm::degrees(std::atan2(-toCenter.y, toCenter.x));
        }
        else if (hideRightWall)
        {
            // Side view: byz7af raye7 gay fo2 el sa2f 3la el Z
            float speed = (m_scene.folder == "living_room") ? 0.95f : 0.65f;
            float phase = horror.time * speed;
            pos = glm::vec3(0.0f, height + 0.02f, (depth * 0.30f) * std::sin(phase));
            yaw = (std::cos(phase) >= 0.0f) ? 0.0f : 180.0f;
        }
        else
        {
            // Front view: byz7af raye7 gay fo2 el sa2f 3la el X
            float speed = (m_scene.folder == "living_room") ? 0.95f : 0.65f;
            float phase = horror.time * speed;
            pos = glm::vec3((width * 0.30f) * std::sin(phase), height + 0.02f, 0.0f);
            yaw = (std::cos(phase) >= 0.0f) ? 90.0f : -90.0f;
        }

        const std::vector<glm::mat4>* bones = nullptr;
        if (hasAnim)
        {
            // 3adel animSpeed hena law 3ayez tbatta2 aw tsarra3 el za7f
            float animSpeed = (m_scene.folder == "living_room") ? 1.45f : 1.35f;
            m_cutawayMonsterAnim->evaluate(*m_cutawayMonsterModel, horror.time * animSpeed, m_boneCache);
            bones = &m_boneCache;
        }

        glm::mat4 cutawayMat = makeGroundedMonsterMatrix(
            *m_cutawayMonsterModel,
            pos,
            yaw,
            5.00f);
        m_cutawayMonsterModel->draw(shader, cutawayMat, glm::vec3(1.15f, 0.95f, 0.95f), bones);
    }

    // rasm ay extraMonsters zawedthom f Scene.cpp
    for (const LoadedExtraMonster& em : m_extraMonsters)
    {
        if (!em.model)
            continue;
        if (em.info.onlyInHorror && !horror.active)
            continue;
        if (em.info.onlyInCutaway && !isCutawayView)
            continue;

        const std::vector<glm::mat4>* bones = nullptr;
        if (em.anim && em.anim->valid())
        {
            em.anim->evaluate(*em.model, horror.time * em.info.animSpeed, m_boneCache);
            bones = &m_boneCache;
        }

        glm::mat4 mat = makeGroundedMonsterMatrix(*em.model, em.info.position, em.info.yawDeg, em.info.height);
        em.model->draw(shader, mat, glm::vec3(-1.0f), bones);
    }
}
