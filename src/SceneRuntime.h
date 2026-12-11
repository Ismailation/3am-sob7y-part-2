#pragma once

#include <filesystem>
#include <memory>
#include <vector>

#include "HorrorSystem.h"
#include "Mesh.h"
#include "Model.h"
#include "Scene.h"
#include "Shader.h"
#include "SkeletalAnimator.h"
#include "Texture.h"

// Owns the GPU resources for one scene: floor, four walls, and every
// imported model instance.
class SceneRuntime
{
public:
    SceneRuntime(const Scene& scene, const std::filesystem::path& assetRoot);

    SceneRuntime(const SceneRuntime&) = delete;
    SceneRuntime& operator=(const SceneRuntime&) = delete;

    void draw(Shader& shader,
              const HorrorSystem& horror,
              const glm::vec3& playerPos,
              bool hideCeiling = false,
              bool hideFrontWall = false,
              bool hideRightWall = false) const;

    const Scene& definition() const { return m_scene; }
    int animObject = -1;
    float animTime = 0.0f;

private:
    void drawLeftWallWithWindow(Shader& shader,
                                float width,
                                float depth,
                                float height,
                                const HorrorSystem& horror) const;

    Scene m_scene;

    std::shared_ptr<Texture> m_floorTexture;
    std::shared_ptr<Texture> m_wallTexture;

    Mesh m_floorMesh;
    Mesh m_wallMesh;
    Mesh m_frameMesh;
    Mesh m_glassMesh;
    Mesh m_nightBackdropMesh;

    struct LoadedExtraMonster
    {
        ExtraMonster info;
        std::unique_ptr<Model> model;
        std::unique_ptr<SkeletalAnimator> anim;
    };

    std::vector<std::unique_ptr<Model>> m_models;
    std::unique_ptr<Model> m_stalkerModel;
    std::unique_ptr<Model> m_windowWatcherModel;
    std::unique_ptr<Model> m_cutawayMonsterModel;
    std::unique_ptr<SkeletalAnimator> m_stalkerAnim;
    std::unique_ptr<SkeletalAnimator> m_windowWatcherAnim;
    std::unique_ptr<SkeletalAnimator> m_cutawayMonsterAnim;
    std::vector<LoadedExtraMonster> m_extraMonsters;
    mutable std::vector<glm::mat4> m_boneCache;
};
