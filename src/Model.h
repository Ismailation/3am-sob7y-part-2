#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <assimp/scene.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "Mesh.h"

struct BoneInfo
{
    int id = 0;
    glm::mat4 offset = glm::mat4(1.0f);
};

struct SkeletonNode
{
    std::string name;
    std::string normalizedName;
    glm::mat4 bindTransform = glm::mat4(1.0f);
    glm::vec3 bindPos = glm::vec3(0.0f);
    glm::quat bindRot = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    glm::vec3 bindScale = glm::vec3(1.0f);
    std::vector<SkeletonNode> children;
};

class Model
{
public:
    static constexpr int MAX_BONES = 100;

    explicit Model(const std::string& path);

    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;
    Model(Model&&) noexcept = default;
    Model& operator=(Model&&) noexcept = default;

    void draw(Shader& shader,
              const glm::mat4& modelMatrix,
              const glm::vec3& tint = glm::vec3(-1.0f),
              const std::vector<glm::mat4>* boneMatrices = nullptr) const;

    const std::string& path() const { return m_path; }
    std::size_t meshCount() const { return m_meshes.size(); }
    const glm::vec3& boundsMin() const { return m_boundsMin; }
    const glm::vec3& boundsMax() const { return m_boundsMax; }

    bool hasSkeleton() const { return m_hasSkeleton; }
    int boneCount() const { return m_boneCounter; }
    const std::unordered_map<std::string, BoneInfo>& boneInfoMap() const { return m_boneInfoMap; }
    const SkeletonNode& skeletonRoot() const { return m_skeletonRoot; }

    static std::string normalizeBoneName(const std::string& raw);

private:
    void load(const std::string& path);
    void processNode(aiNode* node, const aiScene* scene, const glm::mat4& parentTransform);
    Mesh processMesh(aiMesh* mesh, const aiScene* scene, const glm::mat4& nodeTransform);
    SkeletonNode buildSkeletonNode(const aiNode* node);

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

    bool m_hasSkeleton = false;
    int m_boneCounter = 0;
    glm::mat4 m_skinnedMeshTransform = glm::mat4(1.0f);
    std::unordered_map<std::string, BoneInfo> m_boneInfoMap;
    SkeletonNode m_skeletonRoot;
};
