#include "Mesh.h"

#include <cstddef>
#include <utility>

#include <glm/gtc/matrix_inverse.hpp>

Mesh::Mesh(std::vector<Vertex> vertices,
           std::vector<unsigned int> indices,
           std::shared_ptr<Texture> diffuse,
           std::shared_ptr<Texture> opacity,
           const glm::vec3& tint,
           float opacityValue,
           MaterialMode mode,
           float alphaCutoff,
           bool useLumaAlpha)
    : m_indexCount(static_cast<GLsizei>(indices.size())),
      m_diffuse(std::move(diffuse)),
      m_opacityTexture(std::move(opacity)),
      m_tint(tint),
      m_opacity(opacityValue),
      m_mode(mode),
      m_alphaCutoff(alphaCutoff),
      m_useLumaAlpha(useLumaAlpha)
{
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_ebo);

    glBindVertexArray(m_vao);

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(),
                 GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                 indices.data(),
                 GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, position)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, normal)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, texCoord)));

    glEnableVertexAttribArray(3);
    glVertexAttribIPointer(3, 4, GL_INT, sizeof(Vertex),
                           reinterpret_cast<void*>(offsetof(Vertex, boneIds)));

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, boneWeights)));

    glBindVertexArray(0);
}

Mesh::~Mesh()
{
    release();
}

Mesh::Mesh(Mesh&& other) noexcept
    : m_vao(other.m_vao),
      m_vbo(other.m_vbo),
      m_ebo(other.m_ebo),
      m_indexCount(other.m_indexCount),
      m_diffuse(std::move(other.m_diffuse)),
      m_opacityTexture(std::move(other.m_opacityTexture)),
      m_tint(other.m_tint),
      m_opacity(other.m_opacity),
      m_mode(other.m_mode),
      m_alphaCutoff(other.m_alphaCutoff),
      m_useLumaAlpha(other.m_useLumaAlpha)
{
    other.m_vao = 0;
    other.m_vbo = 0;
    other.m_ebo = 0;
    other.m_indexCount = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept
{
    if (this == &other)
        return *this;

    release();

    m_vao = other.m_vao;
    m_vbo = other.m_vbo;
    m_ebo = other.m_ebo;
    m_indexCount = other.m_indexCount;
    m_diffuse = std::move(other.m_diffuse);
    m_opacityTexture = std::move(other.m_opacityTexture);
    m_tint = other.m_tint;
    m_opacity = other.m_opacity;
    m_mode = other.m_mode;
    m_alphaCutoff = other.m_alphaCutoff;
    m_useLumaAlpha = other.m_useLumaAlpha;

    other.m_vao = 0;
    other.m_vbo = 0;
    other.m_ebo = 0;
    other.m_indexCount = 0;

    return *this;
}

void Mesh::draw(Shader& shader,
                const glm::mat4& model,
                const glm::vec2& uvScale,
                const glm::vec3& tintOverride) const
{
    if (m_vao == 0 || m_indexCount == 0)
        return;

    shader.setMat4("uModel", model);
    shader.setMat3("uNormalMatrix", glm::inverseTranspose(glm::mat3(model)));
    shader.setVec2("uUVScale", uvScale);
    shader.setVec3("uTint", tintOverride.x >= 0.0f ? tintOverride : m_tint);
    shader.setFloat("uOpacity", m_opacity);
    shader.setBool("uHasOpacityMap", static_cast<bool>(m_opacityTexture));
    shader.setInt("uMaterialMode", static_cast<int>(m_mode));
    shader.setFloat("uAlphaCutoff", m_alphaCutoff);
    shader.setBool("uUseLumaAlpha", m_useLumaAlpha);

    shader.setInt("uTexture", 0);
    shader.setInt("uOpacityMap", 1);

    // Materials without a base-color texture (for example glass or
    // clock hands) use a white 1x1 texture and rely on their tint.
    if (m_diffuse)
        m_diffuse->bind(0);
    else
        Texture::getWhite()->bind(0);

    if (m_opacityTexture)
        m_opacityTexture->bind(1);
    else
        Texture::getWhite()->bind(1);

    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void Mesh::release()
{
    if (m_ebo != 0)
    {
        glDeleteBuffers(1, &m_ebo);
        m_ebo = 0;
    }
    if (m_vbo != 0)
    {
        glDeleteBuffers(1, &m_vbo);
        m_vbo = 0;
    }
    if (m_vao != 0)
    {
        glDeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
    m_indexCount = 0;
}
