#include "Scene.h"

#include <glm/gtc/matrix_transform.hpp>

glm::mat4 Transform::matrix() const
{
    glm::mat4 result = glm::translate(glm::mat4(1.0f), position);
    result = glm::rotate(result, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    result = glm::rotate(result, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    result = glm::rotate(result, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    result = glm::scale(result, scale);
    return result;
}

std::vector<Scene> createScenes()
{
    std::vector<Scene> scenes;

    // ---------------------------------------------------------------
    // Scene 1: Living Room
    // ---------------------------------------------------------------
    Scene livingRoom;
    livingRoom.name = "Living Room";
    livingRoom.folder = "living_room";
    livingRoom.floorTexture = "wood_floor_diff_1k.jpg";
    livingRoom.wallTexture = "white_plaster_rough_01_diff_1k.jpg";
    livingRoom.floorSize = glm::vec2(12.0f, 9.0f);
    livingRoom.wallHeight = 3.0f;
    livingRoom.boundsMin = glm::vec3(-5.55f, 0.35f, -4.00f);
    livingRoom.boundsMax = glm::vec3(5.55f, 2.70f, 3.90f);
    livingRoom.cameraStart = glm::vec3(0.0f, 1.65f, 3.20f);
    livingRoom.cameraYaw = -90.0f;
    livingRoom.cameraPitch = -4.0f;
    livingRoom.pointLightPos = glm::vec3(-4.15f, 0.9f, -2.5f);
    livingRoom.pointLightColor = glm::vec3(2.0f, 1.4f, 0.8f);
    livingRoom.spotLightPos = glm::vec3(-1.1f, 2.10f, -1.55f);
    livingRoom.spotLightDir = glm::vec3(0.0f, -1.0f, 0.0f);
    livingRoom.spotLightColor = glm::vec3(2.5f, 2.5f, 2.3f);

    livingRoom.objects = {
        {"Sofa", "sofa_03/sofa_03_1k.gltf",
         {{-2.10f, 0.00f, -3.60f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Coffee Table", "CoffeeTable_01/CoffeeTable_01_1k.gltf",
         {{-1.10f, 0.00f, -1.55f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Armchair", "ArmChair_01/ArmChair_01_1k.gltf",
         {{3.25f, 0.00f, -1.15f}, {0.0f, -25.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}, 4, 2.0f, {3.25f, 1.4f, 1.0f}, -90.0f, -25.0f},

        {"TV Console", "ClassicConsole_01/ClassicConsole_01_1k.gltf",
         {{2.50f, 0.00f, 4.12f}, {0.0f, 180.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Television", "Television_01/Television_01_1k.gltf",
         {{2.50f, 0.95f, 4.12f}, {0.0f, 180.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}, 3, 2.5f, {2.5f, 1.4f, 2.0f}, 90.0f, -5.0f},

        {"Bookshelf", "wooden_bookshelf_worn/wooden_bookshelf_worn_1k.gltf",
         {{-4.55f, 0.00f, -4.10f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Potted Plant", "potted_plant_01/potted_plant_01_1k.gltf",
         {{-5.15f, 0.00f, 3.35f}, {0.0f, 20.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Wall Clock", "wall_clock/wall_clock_1k.gltf",
         {{0.00f, 2.25f, -4.46f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}, 2, 2.5f, {0.0f, 1.8f, -2.5f}, -90.0f, 12.0f},

        {"Side Table", "side_table_01/side_table_01_1k.gltf",
         {{-4.15f, 0.00f, -2.50f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Oil Lamp", "vintage_oil_lamp/vintage_oil_lamp_1k.gltf",
         {{-4.15f, 0.55f, -2.50f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}, 1, 2.0f, {-2.8f, 1.3f, -1.6f}, -146.0f, -19.0f},

        {"Chandelier", "Chandelier/Chandelier.glb",
         {{-1.10f, 2.17f, -1.55f}, {0.0f, 0.0f, 0.0f}, {0.125f, 0.125f, 0.125f}}},
    };

    // --- w7osh el Living Room (8ayar el model aw el .fbx animation mn hena) ---
    livingRoom.window = {true, 0.10f, 1.80f, 1.00f, 1.40f};
    livingRoom.stalkerModel = "models/horror/Character_Monster_04.fbx";
    livingRoom.stalkerAnim = "animations/Old Man Idle.fbx";
    livingRoom.windowWatcherModel = "models/horror/Character_Monster.fbx";
    livingRoom.windowWatcherAnim = "animations/Old Man Idle.fbx";
    livingRoom.cutawayMonsterModel = "models/horror/Character_Killer_01.fbx";
    livingRoom.cutawayMonsterAnim = "animations/Running Crawl.fbx";

    // el amaken elly el stalker by-teleport benha gowa el oda
    livingRoom.stalkerAnchors = {
        {-3.60f, 0.0f, -0.50f},
        { 4.50f, 0.0f, -3.50f},
        { 4.60f, 0.0f,  2.50f},
        {-3.60f, 0.0f,  2.80f},
        { 0.80f, 0.0f, -3.50f},
    };

    // --- law 3ayez tzawed wa7sh gdeed f el Living Room (sheel el comment w 3adel el makan) ---
    // livingRoom.extraMonsters = {
    //     // {esm, model, animation (aw ""), makan(x,y,z), yaw, tool, animSpeed, onlyInHorror, onlyInCutaway}
    //     {"Corner Ghost", "models/horror/Character_Monster_03.fbx", "animations/Old Man Idle.fbx",
    //      {2.0f, 0.0f, -3.0f}, 0.0f, 2.0f, 1.0f, true, false},
    // };

    scenes.push_back(std::move(livingRoom));

    // ---------------------------------------------------------------
    // Scene 2: Bedroom / Study
    // ---------------------------------------------------------------
    Scene bedroom;
    bedroom.name = "Bedroom / Study";
    bedroom.folder = "bedroom";
    bedroom.floorTexture = "old_wooden_floor_02_diff_1k.jpg";
    bedroom.wallTexture = "blue_plaster_wall_diff_1k.jpg";
    bedroom.floorSize = glm::vec2(11.0f, 8.0f);
    bedroom.wallHeight = 2.9f;
    bedroom.boundsMin = glm::vec3(-5.15f, 0.35f, -3.65f);
    bedroom.boundsMax = glm::vec3(5.15f, 2.60f, 3.65f);
    bedroom.cameraStart = glm::vec3(0.0f, 1.65f, 3.00f);
    bedroom.cameraYaw = -90.0f;
    bedroom.cameraPitch = -3.0f;
    bedroom.pointLightPos = glm::vec3(-3.45f, 1.05f, -3.25f);
    bedroom.pointLightColor = glm::vec3(2.0f, 1.6f, 1.2f);
    bedroom.spotLightPos = glm::vec3(4.75f, 1.4f, 0.9f);
    bedroom.spotLightDir = glm::vec3(-0.3f, -1.0f, 0.2f);
    bedroom.spotLightColor = glm::vec3(2.5f, 2.3f, 2.0f);

    bedroom.objects = {
        {"Gothic Bed", "GothicBed_01/GothicBed_01_1k.gltf",
         {{-2.10f, 0.00f, -2.65f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Bedside Table", "side_table_tall_01/side_table_tall_01_1k.gltf",
         {{-3.45f, 0.00f, -3.25f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Dresser", "drawer_cabinet/drawer_cabinet_1k.gltf",
         {{5.16f, 0.00f, -2.70f}, {0.0f, -90.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}, 4, 2.0f, {3.0f, 1.5f, -2.7f}, 0.0f, -15.0f},

        {"Ceramic Vase", "ceramic_vase_01/ceramic_vase_01_1k.gltf",
         {{5.16f, 1.88f, -2.70f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Desk", "metal_office_desk/metal_office_desk_1k.gltf",
         {{4.85f, 0.00f, 1.35f}, {0.0f, -90.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Desk Chair", "dining_chair_02/dining_chair_02_1k.gltf",
         {{3.75f, 0.00f, 1.35f}, {0.0f, 90.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Desk Lamp", "desk_lamp_arm_01/desk_lamp_arm_01_1k.gltf",
         {{4.90f, 0.88f, 0.85f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}, 3, 2.0f, {3.3f, 1.6f, 0.85f}, 0.0f, -17.0f},

        {"Wall Mirror", "ornate_mirror_01/ornate_mirror_01_1k.gltf",
         {{1.30f, 1.80f, -3.96f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}, 1, 2.5f, {1.3f, 1.7f, -1.8f}, -90.0f, 2.0f},

        {"Potted Plant", "potted_plant_02/potted_plant_02_1k.gltf",
         {{-4.75f, 0.00f, 3.00f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}},

        {"Grandfather Clock", "vintage_grandfather_clock_01/vintage_grandfather_clock_01_1k.gltf",
         {{-5.15f, 0.00f, -1.60f}, {0.0f, 90.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}, 2, 2.5f, {-3.0f, 1.5f, -1.6f}, 180.0f, -10.0f},

        {"Bedside Lantern", "lantern/lantern.glb",
         {{-3.45f, 0.76f, -3.25f}, {0.0f, 0.0f, 0.0f}, {0.65f, 0.65f, 0.65f}}},
    };

    // --- w7osh el Bedroom (8ayar el model aw el .fbx animation mn hena) ---
    bedroom.window.enabled = false;
    bedroom.stalkerModel = "models/horror/Character_Monster_03.fbx";
    bedroom.stalkerAnim = "animations/Old Man Idle.fbx";
    bedroom.windowWatcherModel = "";
    bedroom.windowWatcherAnim = "";
    bedroom.cutawayMonsterModel = "models/horror/Character_Killer_07.fbx";
    bedroom.cutawayMonsterAnim = "animations/Zombie Crawl.fbx";

    // el amaken elly el stalker by-teleport benha gowa el bedroom
    bedroom.stalkerAnchors = {
        {-4.00f, 0.0f,  0.50f},
        { 3.40f, 0.0f, -3.00f},
        { 3.60f, 0.0f,  2.80f},
        {-0.20f, 0.0f, -2.80f},
    };

    // --- law 3ayez tzawed wa7sh gdeed f el Bedroom (sheel el comment w 3adel el makan) ---
    // bedroom.extraMonsters = {
    //     {"Extra Monster", "models/horror/Character_Monster.fbx", "animations/Old Man Idle.fbx",
    //      {0.0f, 0.0f, -2.0f}, 0.0f, 2.0f, 1.0f, true, false},
    // };

    scenes.push_back(std::move(bedroom));

    return scenes;
}
