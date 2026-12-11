#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "AudioSystem.h"
#include "Camera.h"
#include "HorrorSystem.h"
#include "Model.h"
#include "Scene.h"
#include "SceneRuntime.h"
#include "Shader.h"
#include "Texture.h"

namespace fs = std::filesystem;

namespace
{
struct InputState
{
    bool keys[GLFW_KEY_LAST + 1] = {};

    double lastMouseX = 0.0;
    double lastMouseY = 0.0;
    float mouseDX = 0.0f;
    float mouseDY = 0.0f;
    bool firstMouse = true;
};

enum class ViewMode
{
    FirstPerson,
    ThirdPerson,
    Top,
    Front,
    Side
};

struct AppState
{
    int activeScene = 0;
    bool sceneChanged = false;
    bool viewChanged = false;
    ViewMode viewMode = ViewMode::ThirdPerson;
    ViewMode lastPerspective = ViewMode::ThirdPerson;
    glm::vec3 playerPos = glm::vec3(0.0f);
    float walkPhase = 0.0f;
    bool isMoving = false;
    bool hitBoundary = false;
};

InputState g_input;
AppState g_app;
int g_windowWidth = 1280;
int g_windowHeight = 720;
bool g_pointOn = true;
bool g_spotOn = true;
int g_spotColor = 0;
float g_pointBrightness = 1.0f;
bool g_ePressed = false;
bool g_hPressed = false;
bool g_mPressed = false;
bool g_lightKeyPressed = false;

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
    g_windowWidth = width;
    g_windowHeight = height;
    glViewport(0, 0, width, height);
}

void keyCallback(GLFWwindow*, int key, int, int action, int)
{
    if (key < 0 || key > GLFW_KEY_LAST)
        return;

    if (action == GLFW_PRESS)
    {
        g_input.keys[key] = true;

        if (key == GLFW_KEY_1) { g_app.activeScene = 0; g_app.sceneChanged = true; }
        else if (key == GLFW_KEY_2) { g_app.activeScene = 1; g_app.sceneChanged = true; }
        else if (key == GLFW_KEY_TAB) { g_app.activeScene = 1 - g_app.activeScene; g_app.sceneChanged = true; }
        else if (key == GLFW_KEY_T) { g_app.viewMode = ViewMode::Top; g_app.viewChanged = true; }
        else if (key == GLFW_KEY_F) { g_app.viewMode = ViewMode::Front; g_app.viewChanged = true; }
        else if (key == GLFW_KEY_R) { g_app.viewMode = ViewMode::Side; g_app.viewChanged = true; }
        else if (key == GLFW_KEY_P)
        {
            if (g_app.viewMode == ViewMode::FirstPerson || g_app.viewMode == ViewMode::ThirdPerson)
            {
                g_app.lastPerspective = (g_app.viewMode == ViewMode::FirstPerson)
                                            ? ViewMode::ThirdPerson
                                            : ViewMode::FirstPerson;
            }
            g_app.viewMode = g_app.lastPerspective;
            g_app.viewChanged = true;
        }
        if (key == GLFW_KEY_L)
        {
            g_pointOn = !g_pointOn;
            g_lightKeyPressed = true;
        }
        if (key == GLFW_KEY_K)
        {
            g_spotOn = !g_spotOn;
            g_lightKeyPressed = true;
        }
        if (key == GLFW_KEY_C)
        {
            g_spotColor++;
            if (g_spotColor > 2)
                g_spotColor = 0;
            g_lightKeyPressed = true;
        }
        if (key == GLFW_KEY_EQUAL && g_pointBrightness < 3.0f)
        {
            g_pointBrightness += 0.25f;
            g_lightKeyPressed = true;
        }
        if (key == GLFW_KEY_MINUS && g_pointBrightness > 0.0f)
        {
            g_pointBrightness -= 0.25f;
            g_lightKeyPressed = true;
        }
        if (key == GLFW_KEY_E)
            g_ePressed = true;
        if (key == GLFW_KEY_H)
            g_hPressed = true;
        if (key == GLFW_KEY_M)
            g_mPressed = true;
    }
    else if (action == GLFW_RELEASE)
    {
        g_input.keys[key] = false;
    }
}

void mouseCallback(GLFWwindow*, double x, double y)
{
    if (g_input.firstMouse)
    {
        g_input.lastMouseX = x;
        g_input.lastMouseY = y;
        g_input.firstMouse = false;
        return;
    }

    g_input.mouseDX += static_cast<float>(x - g_input.lastMouseX);
    g_input.mouseDY += static_cast<float>(g_input.lastMouseY - y);

    g_input.lastMouseX = x;
    g_input.lastMouseY = y;
}

void focusCallback(GLFWwindow*, int focused)
{
    if (focused)
    {
        g_input.firstMouse = true;
        g_input.mouseDX = 0.0f;
        g_input.mouseDY = 0.0f;
    }
    else
    {
        for (bool& key : g_input.keys)
            key = false;
    }
}

fs::path findAssetRoot(const char* executablePath)
{
    std::vector<fs::path> candidates;
    std::error_code error;

    candidates.push_back(fs::current_path(error) / "assets");
    candidates.push_back(fs::current_path(error) / ".." / "assets");

    if (executablePath != nullptr)
    {
        const fs::path executable = fs::absolute(executablePath, error);
        if (!error)
            candidates.push_back(executable.parent_path() / "assets");
    }

    for (const fs::path& candidate : candidates)
    {
        if (fs::exists(candidate / "shaders" / "model.vert") &&
            fs::exists(candidate / "models"))
        {
            return fs::weakly_canonical(candidate);
        }
    }

    throw std::runtime_error(
        "Could not find the 'assets' folder. Run the program from the project root "
        "or from the build folder (assets are copied there automatically).");
}

// Short label for the current view mode
const char* viewModeName(ViewMode mode)
{
    switch (mode)
    {
    case ViewMode::FirstPerson: return "1st-Person";
    case ViewMode::ThirdPerson: return "3rd-Person";
    case ViewMode::Top:         return "Top";
    case ViewMode::Front:       return "Front";
    case ViewMode::Side:        return "Side";
    }
    return "Perspective";
}

void updateWindowTitle(GLFWwindow* window, const Scene& scene, bool horrorOn, bool muted)
{
    const std::string horrorTag = horrorOn ? " [HORROR]" : "";
    const std::string muteTag = muted ? " [MUTED]" : "";
    const std::string title =
        "Project 2 | " + scene.name + " [" + viewModeName(g_app.viewMode) + "]" + horrorTag + muteTag +
        " | WASD move, T/F/R/P views, 1/2/Tab scene, E interact, H horror, M mute, Esc quit";
    glfwSetWindowTitle(window, title.c_str());
}

// Build view matrix based on active camera mode
glm::mat4 computeViewMatrix(const Camera& camera,
                            const Scene& scene,
                            ViewMode mode,
                            const HorrorSystem& horror,
                            glm::vec3& outCameraPos)
{
    glm::vec3 up(0.0f, 1.0f, 0.0f);
    const glm::vec3 eye = g_app.playerPos + glm::vec3(0.0f, 1.50f, 0.0f);
    const bool isCutaway = (mode == ViewMode::Top || mode == ViewMode::Front || mode == ViewMode::Side);
    const glm::vec3 shake = horror.cameraShakeOffset(isCutaway);

    glm::vec3 camPos(0.0f);
    glm::vec3 target(0.0f);

    if (mode == ViewMode::FirstPerson)
    {
        camPos = eye + shake;
        target = eye + camera.front() + shake * 0.35f;
    }
    else if (mode == ViewMode::ThirdPerson)
    {
        camPos = eye - camera.front() * 2.2f + glm::vec3(0.0f, 0.25f, 0.0f);
        camPos = glm::clamp(camPos, scene.boundsMin, scene.boundsMax) + shake;
        target = eye + shake * 0.25f;
    }
    else if (mode == ViewMode::Top)
    {
        camPos = glm::vec3(0.0f, 11.5f, 0.0f) + shake;
        target = glm::vec3(0.0f);
        up = glm::vec3(0.0f, 0.0f, -1.0f);
    }
    else if (mode == ViewMode::Front)
    {
        const float z = scene.floorSize.y * 0.5f + 10.5f;
        camPos = glm::vec3(0.0f, scene.wallHeight * 0.55f, z) + shake;
        target = glm::vec3(0.0f, scene.wallHeight * 0.45f, 0.0f);
    }
    else
    {
        const float x = scene.floorSize.x * 0.5f + 10.5f;
        camPos = glm::vec3(x, scene.wallHeight * 0.55f, 0.0f) + shake;
        target = glm::vec3(0.0f, scene.wallHeight * 0.45f, 0.0f);
    }

    const float rollRad = horror.cameraRollRadians(isCutaway);
    if (std::abs(rollRad) > 0.0001f)
    {
        const glm::vec3 viewForward = glm::normalize(target - camPos);
        const glm::mat4 rollMat = glm::rotate(glm::mat4(1.0f), rollRad, viewForward);
        up = glm::normalize(glm::vec3(rollMat * glm::vec4(up, 0.0f)));
    }

    outCameraPos = camPos;
    return glm::lookAt(camPos, target, up);
}

void renderSceneFrame(Shader& shader,
                      const Camera& camera,
                      const SceneRuntime& scene,
                      const Model& playerModel,
                      const HorrorSystem& horror,
                      int width,
                      int height,
                      const glm::vec3& lightDirection,
                      const glm::vec3& lightColor,
                      const glm::vec3& ambientColor)
{
    const bool isCutaway = (g_app.viewMode == ViewMode::Top ||
                            g_app.viewMode == ViewMode::Front ||
                            g_app.viewMode == ViewMode::Side);

    glm::vec3 basePointColor = scene.definition().pointLightColor * g_pointBrightness;
    if (!g_pointOn)
        basePointColor = glm::vec3(0.0f);

    glm::vec3 baseSpotColor = scene.definition().spotLightColor;
    if (g_spotColor == 1)
        baseSpotColor = glm::vec3(2.5f, 0.3f, 0.3f);
    else if (g_spotColor == 2)
        baseSpotColor = glm::vec3(0.3f, 0.5f, 2.5f);
    if (!g_spotOn)
        baseSpotColor = glm::vec3(0.0f);

    const HorrorLights hl = horror.computeLights(
        lightColor,
        ambientColor,
        basePointColor,
        scene.definition().spotLightDir,
        baseSpotColor,
        isCutaway && scene.animObject == -1);

    glViewport(0, 0, width, height);
    glClearColor(hl.clearColor.r, hl.clearColor.g, hl.clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    shader.use();
    glm::vec3 activeCamPos = camera.position;
    const glm::mat4 viewMat = (scene.animObject != -1)
                                  ? camera.view()
                                  : computeViewMatrix(camera, scene.definition(), g_app.viewMode, horror, activeCamPos);
    shader.setMat4("uView", viewMat);
    shader.setMat4("uProjection",
                   camera.projection(static_cast<float>(width) /
                                     static_cast<float>(height)));
    shader.setVec3("uLightDirection", lightDirection);
    shader.setVec3("uLightColor", hl.dirColor);
    shader.setVec3("uAmbientColor", hl.ambientColor);
    shader.setVec3("uPointLightPos", scene.definition().pointLightPos);
    shader.setVec3("uPointLightColor", hl.pointColor);
    shader.setVec3("uSpotLightPos", scene.definition().spotLightPos);
    shader.setVec3("uSpotLightDir", hl.spotDir);
    shader.setVec3("uSpotLightColor", hl.spotColor);
    shader.setVec3("uCameraPos", activeCamPos);
    shader.setFloat("uFogDensity", hl.fogDensity);
    shader.setVec3("uFogColor", hl.fogColor);

    scene.draw(shader,
               horror,
               g_app.playerPos,
               g_app.viewMode == ViewMode::Top,
               g_app.viewMode == ViewMode::Front,
               g_app.viewMode == ViewMode::Side);

    if (g_app.viewMode != ViewMode::FirstPerson)
    {
        const float walkBobY = g_app.isMoving ? (0.045f * std::abs(std::sin(g_app.walkPhase))) : 0.0f;
        const float walkSwayDeg = g_app.isMoving ? (3.2f * std::sin(g_app.walkPhase)) : 0.0f;
        glm::mat4 playerMatrix = glm::translate(glm::mat4(1.0f), g_app.playerPos + glm::vec3(0.0f, walkBobY, 0.0f));
        playerMatrix = glm::rotate(playerMatrix, glm::radians(90.0f - camera.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
        if (std::abs(walkSwayDeg) > 0.01f)
            playerMatrix = glm::rotate(playerMatrix, glm::radians(walkSwayDeg), glm::vec3(0.0f, 0.0f, 1.0f));
        playerMatrix = glm::scale(playerMatrix, glm::vec3(0.62f));
        playerModel.draw(shader, playerMatrix);
    }

    glFinish();
}

void processInput(GLFWwindow* window,
                  float deltaTime,
                  Camera& camera,
                  const Scene& scene)
{
    if (g_input.keys[GLFW_KEY_ESCAPE])
        glfwSetWindowShouldClose(window, GLFW_TRUE);

    camera.addMouseDelta(g_input.mouseDX, g_input.mouseDY);

    float dYaw = 0.0f;
    float dPitch = 0.0f;
    if (g_input.keys[GLFW_KEY_LEFT])  dYaw -= camera.turnSpeed * deltaTime;
    if (g_input.keys[GLFW_KEY_RIGHT]) dYaw += camera.turnSpeed * deltaTime;
    if (g_input.keys[GLFW_KEY_UP])    dPitch += camera.turnSpeed * deltaTime;
    if (g_input.keys[GLFW_KEY_DOWN])  dPitch -= camera.turnSpeed * deltaTime;
    camera.addTurnDelta(dYaw, dPitch);

    glm::vec3 movement(0.0f);
    const glm::vec3 forward = camera.flatFront();
    const glm::vec3 right = camera.flatRight();

    if (g_input.keys[GLFW_KEY_W]) movement += forward;
    if (g_input.keys[GLFW_KEY_S]) movement -= forward;
    if (g_input.keys[GLFW_KEY_D]) movement += right;
    if (g_input.keys[GLFW_KEY_A]) movement -= right;

    g_app.isMoving = false;
    g_app.hitBoundary = false;

    if (glm::length(movement) > 0.0001f)
    {
        const glm::vec3 desired = g_app.playerPos + glm::normalize(movement) * camera.moveSpeed * deltaTime;
        const float clampedX = std::clamp(desired.x, scene.boundsMin.x, scene.boundsMax.x);
        const float clampedZ = std::clamp(desired.z, scene.boundsMin.z, scene.boundsMax.z);

        if (std::abs(desired.x - clampedX) > 0.001f || std::abs(desired.z - clampedZ) > 0.001f)
            g_app.hitBoundary = true;

        const glm::vec3 actualDelta(clampedX - g_app.playerPos.x, 0.0f, clampedZ - g_app.playerPos.z);
        if (glm::length(actualDelta) > 0.0005f)
        {
            g_app.isMoving = true;
            g_app.walkPhase += deltaTime * 8.5f;
        }

        g_app.playerPos.x = clampedX;
        g_app.playerPos.z = clampedZ;
    }

    g_app.playerPos.y = 0.0f;

    g_input.mouseDX = 0.0f;
    g_input.mouseDY = 0.0f;
}
} // namespace

int main(int argc, char** argv)
{
    try
    {
        if (!glfwInit())
            throw std::runtime_error("Failed to initialize GLFW.");

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_SAMPLES, 4);

#ifdef __APPLE__
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

        GLFWwindow* window = glfwCreateWindow(1280, 720, "Project 2 - Part 1", nullptr, nullptr);
        if (!window)
        {
            glfwTerminate();
            throw std::runtime_error("Failed to create the GLFW window.");
        }

        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);

        if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
        {
            glfwDestroyWindow(window);
            glfwTerminate();
            throw std::runtime_error("Failed to initialize GLAD.");
        }

        glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
        glfwSetKeyCallback(window, keyCallback);
        glfwSetCursorPosCallback(window, mouseCallback);
        glfwSetWindowFocusCallback(window, focusCallback);
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

        // Raw motion avoids the fake jumps caused by the cursor being
        // recentred while it is hidden.
        if (glfwRawMouseMotionSupported())
            glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);

        glfwGetFramebufferSize(window, &g_windowWidth, &g_windowHeight);
        glViewport(0, 0, g_windowWidth, g_windowHeight);

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_MULTISAMPLE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_CULL_FACE); // Poly Haven models are double-sided.
        glClearColor(0.055f, 0.06f, 0.07f, 1.0f);

        // Create the 1x1 helper textures up front so they don't get
        // created in the middle of the first draw.
        Texture::getWhite();
        Texture::getFallback();

        std::cout << "OpenGL:   " << glGetString(GL_VERSION) << "\n";
        std::cout << "Renderer: " << glGetString(GL_RENDERER) << "\n";

        const fs::path assetRoot = findAssetRoot(argc > 0 ? argv[0] : nullptr);
        std::cout << "Assets:   " << assetRoot << "\n\n";

        std::vector<Scene> sceneDefinitions = createScenes();
        std::vector<std::unique_ptr<SceneRuntime>> scenes;
        scenes.reserve(sceneDefinitions.size());

        for (const Scene& definition : sceneDefinitions)
        {
            std::cout << "Loading " << definition.name << "...\n";
            scenes.push_back(std::make_unique<SceneRuntime>(definition, assetRoot));
        }

        std::cout << "\nLoading player asset for Part 2...\n";
        Model playerModel((assetRoot / PLAYER_MODEL_FILE).string());
        std::cout << "Player model ready: " << PLAYER_MODEL_FILE
                  << " (" << playerModel.meshCount() << " meshes)\n\n";

        Shader shader((assetRoot / "shaders" / "model.vert").string(),
                      (assetRoot / "shaders" / "model.frag").string());

        Camera camera;

        // Usage: Project2.exe [--scene bedroom|living]
        for (int i = 1; i < argc; ++i)
        {
            const std::string argument = argv[i];

            if (argument == "--scene" && i + 1 < argc)
            {
                const std::string value = argv[++i];

                if (value == "bedroom" || value == "2")
                    g_app.activeScene = 1;
                else if (value == "living" || value == "living_room" || value == "1")
                    g_app.activeScene = 0;
                else
                    std::cerr << "Unknown scene '" << value << "', using the living room.\n";
            }
        }

        AudioSystem audio;
        std::cout << "Initializing audio...\n";
        audio.init(assetRoot);
        std::cout << "\n";

        HorrorSystem horror;

        // Put player at the scene start position
        auto resetPlayerForScene = [&](const Scene& scene)
        {
            g_app.playerPos = glm::vec3(scene.cameraStart.x, 0.0f, scene.cameraStart.z);
            camera.reset(scene.cameraStart, scene.cameraYaw, scene.cameraPitch);
            updateWindowTitle(window, scene, horror.active, audio.isMuted());
        };

        resetPlayerForScene(scenes[g_app.activeScene]->definition());

        // Part 1: one simple directional light + ambient.  Part 3 will
        // replace this with directional + point + spot lights.
        const glm::vec3 lightDirection = glm::normalize(glm::vec3(-0.35f, -1.0f, -0.25f));
        const glm::vec3 lightColor = glm::vec3(1.0f, 0.93f, 0.82f) * 0.4f;
        const glm::vec3 ambientColor = glm::vec3(0.12f, 0.12f, 0.14f);

        float lastFrame = static_cast<float>(glfwGetTime());
        float footstepTimer = 0.0f;
        float boundaryCooldown = 0.0f;
        bool stepAlt = false;
        glm::vec3 savedPos(0.0f);
        float savedYaw = 0.0f;
        float savedPitch = 0.0f;
        float targetYaw = 0.0f;

        while (!glfwWindowShouldClose(window))
        {
            const float now = static_cast<float>(glfwGetTime());
            float deltaTime = now - lastFrame;
            lastFrame = now;

            // Clamp huge pauses (window drag, debugger) so movement stays sane.
            deltaTime = std::min(deltaTime, 0.1f);

            glfwPollEvents();
            if (g_app.sceneChanged)
            {
                g_app.sceneChanged = false;
                for (auto& s : scenes)
                {
                    s->animObject = -1;
                    s->animTime = 0.0f;
                }
                resetPlayerForScene(scenes[g_app.activeScene]->definition());
                horror.onSceneChanged(g_app.activeScene,
                                      g_app.playerPos,
                                      camera.flatFront(),
                                      scenes[g_app.activeScene]->definition());
                audio.play("light_switch", 0.65f, 0.72f);
            }

            SceneRuntime& current = *scenes[g_app.activeScene];
            const Scene& currentScene = current.definition();

            if (g_mPressed)
            {
                g_mPressed = false;
                audio.toggleMute();
                updateWindowTitle(window, currentScene, horror.active, audio.isMuted());
            }

            if (g_lightKeyPressed)
            {
                g_lightKeyPressed = false;
                audio.play("light_switch", 0.70f, 1.0f);
            }

            if (g_hPressed)
            {
                g_hPressed = false;
                horror.toggle(g_app.activeScene, g_app.playerPos, camera.flatFront(), currentScene);
                if (horror.active)
                    audio.play("teleport", 0.85f, 0.92f);
                updateWindowTitle(window, currentScene, horror.active, audio.isMuted());
            }

            if (current.animObject == -1)
            {
                processInput(window, deltaTime, camera, currentScene);
            }
            else
            {
                g_app.isMoving = false;
                g_app.hitBoundary = false;
                g_input.mouseDX = 0.0f;
                g_input.mouseDY = 0.0f;
                if (g_input.keys[GLFW_KEY_ESCAPE])
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
            }

            // sot el mashy w el khabta f el 7eta (boundary)
            if (boundaryCooldown > 0.0f)
                boundaryCooldown = std::max(0.0f, boundaryCooldown - deltaTime);
            if (g_app.hitBoundary && boundaryCooldown <= 0.0f)
            {
                // law zawedt sot "wall_bump" f AudioSystem.cpp, shagh'alo hena:
                // audio.play("wall_bump", 0.50f, 1.0f);
                audio.play("footstep", 0.30f, 0.55f);
                boundaryCooldown = 0.55f;
            }

            if (g_app.isMoving)
            {
                footstepTimer -= deltaTime;
                if (footstepTimer <= 0.0f)
                {
                    stepAlt = !stepAlt;
                    audio.play("footstep", 0.55f, stepAlt ? 0.94f : 1.07f);
                    footstepTimer = 0.42f;
                }
            }
            else
            {
                footstepTimer = 0.08f;
            }

            horror.update(deltaTime, g_app.activeScene, g_app.playerPos, camera.flatFront(), currentScene);

            // aswat el horror mode (el stalker w el wa7sh elly barra el shebak)
            if (horror.active && horror.justTeleported)
                audio.play("teleport", 0.95f, 1.08f);
            if (horror.active && horror.justGlassCreepCue)
            {
                float pitch = 0.90f + 0.18f * (0.5f + 0.5f * std::sin(horror.time * 3.1f));
                audio.play("glass_wipe", 0.88f, pitch);
            }

            bool nearWindow = false;
            if (currentScene.window.enabled)
            {
                glm::vec2 winXZ(-currentScene.floorSize.x * 0.5f, currentScene.window.centerZ);
                glm::vec2 playerXZ(g_app.playerPos.x, g_app.playerPos.z);
                nearWindow = glm::length(winXZ - playerXZ) < 3.4f;
            }
            audio.updateHorrorAudio(horror.active, horror.blend, nearWindow);

            if (g_app.viewChanged)
            {
                g_app.viewChanged = false;
                audio.play("light_switch", 0.42f, 1.38f);
                updateWindowTitle(window, currentScene, horror.active, audio.isMuted());
            }

            if (g_ePressed)
            {
                g_ePressed = false;

                if (current.animObject == -1)
                {
                    const glm::vec3 eyePos = g_app.playerPos + glm::vec3(0.0f, 1.50f, 0.0f);
                    for (int i = 0; i < (int)currentScene.objects.size(); i++)
                    {
                        const SceneObject& obj = currentScene.objects[i];
                        if (obj.animType == 0)
                            continue;

                        glm::vec3 toObj = obj.transform.position - eyePos;
                        toObj.y = 0.0f;
                        float dist = glm::length(toObj);
                        if (dist > obj.range || dist < 0.01f)
                            continue;

                        float d = glm::dot(camera.flatFront(), glm::normalize(toObj));
                        d = glm::clamp(d, -1.0f, 1.0f);
                        float angle = glm::degrees(std::acos(d));

                        if (angle < 30.0f)
                        {
                            std::cout << "Interacting with " << obj.name << "\n";
                            // law zawedt sot "interact" f AudioSystem.cpp, shagh'alo hena badal "teleport":
                            // audio.play("interact", 0.75f, 1.0f);
                            audio.play("teleport", 0.48f, 0.76f);
                            current.animObject = i;
                            current.animTime = 0.0f;
                            savedPos = eyePos;
                            savedYaw = camera.yaw;
                            savedPitch = camera.pitch;

                            targetYaw = obj.camYaw;
                            while (targetYaw - savedYaw > 180.0f)
                                targetYaw -= 360.0f;
                            while (targetYaw - savedYaw < -180.0f)
                                targetYaw += 360.0f;
                            break;
                        }
                    }
                }
            }

            if (current.animObject != -1)
            {
                current.animTime += deltaTime;

                const SceneObject& obj = current.definition().objects[current.animObject];
                float t = current.animTime;
                float k = 1.0f;
                if (t < 0.5f)
                    k = t / 0.5f;
                else if (t > 1.5f)
                    k = (2.0f - t) / 0.5f;
                k = glm::clamp(k, 0.0f, 1.0f);

                camera.position = glm::mix(savedPos, obj.camPos, k);
                camera.yaw = glm::mix(savedYaw, targetYaw, k);
                camera.pitch = glm::mix(savedPitch, obj.camPitch, k);

                if (current.animTime > 2.0f)
                {
                    current.animObject = -1;
                    current.animTime = 0.0f;
                    camera.position = savedPos;
                    camera.yaw = savedYaw;
                    camera.pitch = savedPitch;
                }
            }

            glfwGetFramebufferSize(window, &g_windowWidth, &g_windowHeight);
            if (g_windowHeight == 0)
            {
                glfwSwapBuffers(window);
                continue;
            }

            renderSceneFrame(shader, camera, current, playerModel, horror,
                             g_windowWidth, g_windowHeight,
                             lightDirection, lightColor, ambientColor);

            glfwSwapBuffers(window);
        }

        glfwDestroyWindow(window);
        glfwTerminate();
        return 0;
    }
    catch (const std::exception& exception)
    {
        std::cerr << "Fatal error: " << exception.what() << "\n";
        glfwTerminate();
        return 1;
    }
}
