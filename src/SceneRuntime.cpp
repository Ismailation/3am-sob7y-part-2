#include "SceneRuntime.h"

#include <iostream>

#include <cmath>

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

        m_models[i]->draw(shader, model, tint);
    }
}
