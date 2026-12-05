#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>

// The player asset is defined here for Part 2.  Part 1 loads it once
// to make sure the file/texture pipeline works, but does not draw it yet.
inline constexpr const char* PLAYER_MODEL_FILE = "models/player/character-a.obj";

struct Transform
{
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 rotation = glm::vec3(0.0f); // degrees, applied Y -> X -> Z
    glm::vec3 scale = glm::vec3(1.0f);

    glm::mat4 matrix() const;
};

struct SceneObject
{
    std::string name;
    std::string modelFile; // relative to assets/models/<scene folder>/
    Transform transform;
};

struct Scene
{
    std::string name;
    std::string folder;

    std::string floorTexture;
    std::string wallTexture;

    glm::vec2 floorSize = glm::vec2(12.0f, 9.0f); // X, Z
    float wallHeight = 3.0f;

    glm::vec3 boundsMin = glm::vec3(-5.5f, 0.35f, -4.0f);
    glm::vec3 boundsMax = glm::vec3(5.5f, 2.7f, 4.0f);

    glm::vec3 cameraStart = glm::vec3(0.0f, 1.65f, 3.5f);
    float cameraYaw = -90.0f;
    float cameraPitch = -3.0f;

    std::vector<SceneObject> objects;
};

// Both scenes use the same "house" theme but different rooms and
// completely different model sets.
std::vector<Scene> createScenes();
