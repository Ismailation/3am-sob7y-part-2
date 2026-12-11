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
    int animType = 0;
    float range = 2.0f;
    glm::vec3 camPos = glm::vec3(0.0f);
    float camYaw = 0.0f;
    float camPitch = 0.0f;
};

// el shebak elly 3la el 7eta el shmal
struct WindowSpec
{
    bool enabled = false;
    float centerZ = 0.1f;
    float width = 1.8f;
    float bottomY = 1.0f;
    float height = 1.4f;
};

// law 3ayez tzawed wa7sh gdeed f ay oda:
// zawed wa7ed mn dol f scene.extraMonsters gowa Scene.cpp (fee misal ma3molo comment henak)
struct ExtraMonster
{
    std::string name;
    std::string modelFile;           // msln "models/horror/Character_Monster.fbx"
    std::string animFile;            // optional - msln "animations/Old Man Idle.fbx"
    glm::vec3 position = glm::vec3(0.0f);
    float yawDeg = 0.0f;             // baseet feen bel degrees
    float height = 2.0f;             // tool el wa7sh bel meter
    float animSpeed = 1.0f;          // sor3et el animation
    bool onlyInHorror = true;        // true = yban f el horror mode bas
    bool onlyInCutaway = false;      // true = yban f Top/Front/Side bas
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

    glm::vec3 pointLightPos = glm::vec3(0.0f, 2.5f, 0.0f);
    glm::vec3 pointLightColor = glm::vec3(1.0f);
    glm::vec3 spotLightPos = glm::vec3(0.0f, 2.8f, 0.0f);
    glm::vec3 spotLightDir = glm::vec3(0.0f, -1.0f, 0.0f);
    glm::vec3 spotLightColor = glm::vec3(1.0f);

    // --- el horror mode (el shebak + el w7osh + amaken el teleport) ---
    WindowSpec window;
    std::string stalkerModel;
    std::string stalkerAnim;
    std::string windowWatcherModel;
    std::string windowWatcherAnim;
    std::string cutawayMonsterModel;
    std::string cutawayMonsterAnim;
    std::vector<glm::vec3> stalkerAnchors;
    std::vector<ExtraMonster> extraMonsters;
};  

// Both scenes use the same "house" theme but different rooms and
// completely different model sets.
std::vector<Scene> createScenes();
