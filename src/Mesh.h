#pragma once

#include <memory>
#include <vector>

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "Shader.h"
#include "Texture.h"

struct Vertex
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
    glm::ivec4 boneIds = glm::ivec4(-1);
    glm::vec4 boneWeights = glm::vec4(0.0f);
};

enum class MaterialMode : int
{
    Opaque = 0,
    Cutout = 1,
    Glass = 2,
    EmissiveFlame = 3
};

class Mesh
{
public:
    Mesh() = default;
    Mesh(std::vector<Vertex> vertices,
         std::vector<unsigned int> indices,
         std::shared_ptr<Texture> diffuse,
         std::shared_ptr<Texture> opacity = nullptr,
         const glm::vec3& tint = glm::vec3(1.0f),
         float opacityValue = 1.0f,
         MaterialMode mode = MaterialMode::Opaque,
         float alphaCutoff = 0.25f,
         bool useLumaAlpha = false);

    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void draw(Shader& shader,
              const glm::mat4& model,
              const glm::vec2& uvScale = glm::vec2(1.0f),
              const glm::vec3& tintOverride = glm::vec3(-1.0f)) const;

    bool empty() const { return m_vao == 0; }
    MaterialMode materialMode() const { return m_mode; }

private:
    void release();

    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    GLsizei m_indexCount = 0;

    std::shared_ptr<Texture> m_diffuse;
    std::shared_ptr<Texture> m_opacityTexture;
    glm::vec3 m_tint = glm::vec3(1.0f);
    float m_opacity = 1.0f;
    MaterialMode m_mode = MaterialMode::Opaque;
    float m_alphaCutoff = 0.25f;
    bool m_useLumaAlpha = false;
};
