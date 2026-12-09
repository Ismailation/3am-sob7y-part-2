#pragma once

#include <filesystem>
#include <memory>
#include <vector>

#include "Mesh.h"
#include "Model.h"
#include "Scene.h"
#include "Shader.h"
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
              bool hideCeiling = false,
              bool hideFrontWall = false,
              bool hideRightWall = false) const;

    const Scene& definition() const { return m_scene; }
        int animObject = -1;
    float animTime = 0.0f;
    
private:
    Scene m_scene;

    std::shared_ptr<Texture> m_floorTexture;
    std::shared_ptr<Texture> m_wallTexture;

    Mesh m_floorMesh;
    Mesh m_wallMesh;

    std::vector<std::unique_ptr<Model>> m_models;
};
