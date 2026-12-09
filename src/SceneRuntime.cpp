#include "SceneRuntime.h"

#include <iostream>

#include <glm/gtc/matrix_transform.hpp>

#include "Primitives.h"

namespace fs = std::filesystem;

SceneRuntime::SceneRuntime(const Scene& scene, const fs::path& assetRoot)
    : m_scene(scene)
{
    m_floorTexture = Texture::getOrLoad((assetRoot / "textures" / scene.floorTexture).string(), true);
    m_wallTexture = Texture::getOrLoad((assetRoot / "textures" / scene.wallTexture).string(), true);

    m_floorMesh = Primitives::makeFloor(m_floorTexture);
    m_wallMesh = Primitives::makeWall(m_wallTexture);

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
}

void SceneRuntime::draw(Shader& shader,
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

    // Left wall (normal +X).
    const glm::mat4 leftWall =
        glm::translate(identity, glm::vec3(-width * 0.5f, height * 0.5f, 0.0f)) *
        glm::rotate(identity, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
        glm::scale(identity, glm::vec3(depth, height, 1.0f));
    m_wallMesh.draw(shader, leftWall, glm::vec2(depth / 2.5f, height / 2.5f), white);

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

    // Imported models, each with its own translation/rotation/scale.
    for (std::size_t i = 0; i < m_models.size(); ++i)
        m_models[i]->draw(shader, m_scene.objects[i].transform.matrix());
}
