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
         float opacityValue = 1.0f);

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
};
