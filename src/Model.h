#pragma once

#include <memory>
#include <string>
#include <vector>

#include <assimp/scene.h>

#include "Mesh.h"

class Model
{
public:
    explicit Model(const std::string& path);

    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;
    Model(Model&&) noexcept = default;
    Model& operator=(Model&&) noexcept = default;

    void draw(Shader& shader, const glm::mat4& modelMatrix, const glm::vec3& tint = glm::vec3(-1.0f)) const;
    
    const std::string& path() const { return m_path; }
    std::size_t meshCount() const { return m_meshes.size(); }
    const glm::vec3& boundsMin() const { return m_boundsMin; }
    const glm::vec3& boundsMax() const { return m_boundsMax; }

private:
    void load(const std::string& path);
    void processNode(aiNode* node, const aiScene* scene, const glm::mat4& parentTransform);
    Mesh processMesh(aiMesh* mesh, const aiScene* scene, const glm::mat4& nodeTransform);

    std::shared_ptr<Texture> loadMaterialTexture(aiMaterial* material,
                                                 aiTextureType type,
                                                 const aiScene* scene,
                                                 bool srgb);

    std::string m_path;
    std::string m_directory;
    std::vector<Mesh> m_meshes;
    glm::vec3 m_boundsMin = glm::vec3(0.0f);
    glm::vec3 m_boundsMax = glm::vec3(0.0f);
    bool m_hasBounds = false;
};
