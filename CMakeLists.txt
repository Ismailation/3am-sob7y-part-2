cmake_minimum_required(VERSION 3.20)

project(Project2_3DWorld LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

include(FetchContent)

# ---------------------------------------------------------------
# GLFW (window + input)
# ---------------------------------------------------------------
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(glfw)

# ---------------------------------------------------------------
# Assimp (OBJ / FBX / glTF loading).  Only the importers we need
# are built, which keeps the first configure/build reasonably short.
# ---------------------------------------------------------------
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_EXPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG        v5.4.3
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(assimp)

# ---------------------------------------------------------------
# Local OpenGL loader + source files
# ---------------------------------------------------------------
add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

add_executable(Project2
    src/main.cpp
    src/AudioSystem.cpp
    src/Camera.cpp
    src/HorrorSystem.cpp
    src/Mesh.cpp
    src/Model.cpp
    src/Primitives.cpp
    src/Scene.cpp
    src/SceneRuntime.cpp
    src/Shader.cpp
    src/SkeletalAnimator.cpp
    src/Texture.cpp
)

target_include_directories(Project2 PRIVATE
    src
    external
    external/stb
)

target_link_libraries(Project2 PRIVATE glad glfw)

if (TARGET assimp::assimp)
    target_link_libraries(Project2 PRIVATE assimp::assimp)
else()
    target_link_libraries(Project2 PRIVATE assimp)
endif()

if (WIN32)
    target_compile_definitions(Project2 PRIVATE NOMINMAX)
    target_link_libraries(Project2 PRIVATE opengl32)
elseif (APPLE)
    target_link_libraries(Project2 PRIVATE "-framework OpenGL")
else()
    target_link_libraries(Project2 PRIVATE GL ${CMAKE_DL_LIBS})
endif()

# Copy assets next to the executable so the program also runs when
# started from the build folder / by double-clicking.
add_custom_command(TARGET Project2 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:Project2>/assets"
    COMMENT "Copying assets next to executable"
)

# Nice-to-have compiler warnings (kept non-fatal).
if (MSVC)
    target_compile_options(Project2 PRIVATE /W3)
else()
    target_compile_options(Project2 PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()
