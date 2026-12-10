#include "Model.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <utility>

#include <assimp/GltfMaterial.h>
#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <glm/gtc/matrix_inverse.hpp>

namespace fs = std::filesystem;

namespace
{
glm::mat4 aiToGlm(const aiMatrix4x4& m)
{
    return glm::mat4(
        m.a1, m.b1, m.c1, m.d1,
        m.a2, m.b2, m.c2, m.d2,
        m.a3, m.b3, m.c3, m.d3,
        m.a4, m.b4, m.c4, m.d4);
}

std::string toLower(std::string s)
{
    for (char& ch : s)
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
} // namespace

Model::Model(const std::string& path)
{
    load(path);
}

void Model::load(const std::string& path)
{
    m_path = path;
    m_directory = fs::path(path).parent_path().string();

    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        path,
        aiProcess_Triangulate |
        aiProcess_GenSmoothNormals |
        aiProcess_JoinIdenticalVertices);

    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode)
        throw std::runtime_error("Assimp could not load '" + path + "': " + importer.GetErrorString());

    processNode(scene->mRootNode, scene, glm::mat4(1.0f));

    if (m_meshes.empty())
        throw std::runtime_error("Model has no meshes: " + path);
}

void Model::draw(Shader& shader, const glm::mat4& modelMatrix, const glm::vec3& tint) const
{
    bool hasTransparent = false;
    for (const Mesh& mesh : m_meshes)
    {
        const MaterialMode mode = mesh.materialMode();
        if (mode == MaterialMode::Opaque || mode == MaterialMode::Cutout)
            mesh.draw(shader, modelMatrix, glm::vec2(1.0f), tint);
        else
            hasTransparent = true;
    }

    if (!hasTransparent)
        return;

    glDepthMask(GL_FALSE);
    for (const Mesh& mesh : m_meshes)
    {
        if (mesh.materialMode() == MaterialMode::EmissiveFlame)
            mesh.draw(shader, modelMatrix, glm::vec2(1.0f), tint);
    }
    for (const Mesh& mesh : m_meshes)
    {
        if (mesh.materialMode() == MaterialMode::Glass)
            mesh.draw(shader, modelMatrix, glm::vec2(1.0f), tint);
    }
    glDepthMask(GL_TRUE);
}

void Model::processNode(aiNode* node, const aiScene* scene, const glm::mat4& parentTransform)
{
    const glm::mat4 nodeTransform = parentTransform * aiToGlm(node->mTransformation);

    for (unsigned int i = 0; i < node->mNumMeshes; ++i)
    {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        m_meshes.push_back(processMesh(mesh, scene, nodeTransform));
    }

    for (unsigned int i = 0; i < node->mNumChildren; ++i)
        processNode(node->mChildren[i], scene, nodeTransform);
}

Mesh Model::processMesh(aiMesh* mesh, const aiScene* scene, const glm::mat4& nodeTransform)
{
    std::vector<Vertex> vertices;
    vertices.reserve(mesh->mNumVertices);

    const glm::mat3 normalMatrix = glm::inverseTranspose(glm::mat3(nodeTransform));

    for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
    {
        Vertex vertex{};

        const glm::vec4 pos = nodeTransform * glm::vec4(mesh->mVertices[i].x,
                                                        mesh->mVertices[i].y,
                                                        mesh->mVertices[i].z,
                                                        1.0f);
        vertex.position = glm::vec3(pos);

        if (!m_hasBounds)
        {
            m_boundsMin = vertex.position;
            m_boundsMax = vertex.position;
            m_hasBounds = true;
        }
        else
        {
            m_boundsMin = glm::min(m_boundsMin, vertex.position);
            m_boundsMax = glm::max(m_boundsMax, vertex.position);
        }

        if (mesh->mNormals)
        {
            const glm::vec3 n(mesh->mNormals[i].x,
                              mesh->mNormals[i].y,
                              mesh->mNormals[i].z);
            vertex.normal = glm::normalize(normalMatrix * n);
        }
        else
        {
            vertex.normal = glm::normalize(normalMatrix * glm::vec3(0.0f, 1.0f, 0.0f));
        }

        if (mesh->mTextureCoords[0])
        {
            vertex.texCoord = glm::vec2(mesh->mTextureCoords[0][i].x,
                                        mesh->mTextureCoords[0][i].y);
        }
        else
        {
            vertex.texCoord = glm::vec2(0.0f);
        }

        vertices.push_back(vertex);
    }

    std::vector<unsigned int> indices;
    for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
    {
        const aiFace& face = mesh->mFaces[i];

        // aiProcess_Triangulate normally gives us triangles, but handle
        // larger polygons just in case.
        for (unsigned int j = 1; j + 1 < face.mNumIndices; ++j)
        {
            indices.push_back(face.mIndices[0]);
            indices.push_back(face.mIndices[j]);
            indices.push_back(face.mIndices[j + 1]);
        }
    }

    std::shared_ptr<Texture> diffuse;
    std::shared_ptr<Texture> opacity;
    glm::vec3 tint(1.0f);
    float opacityValue = 1.0f;
    MaterialMode materialMode = MaterialMode::Opaque;
    float alphaCutoff = 0.25f;
    bool useLumaAlpha = false;

    if (mesh->mMaterialIndex < scene->mNumMaterials)
    {
        aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

        diffuse = loadMaterialTexture(material, aiTextureType_BASE_COLOR, scene, true);
        if (!diffuse)
            diffuse = loadMaterialTexture(material, aiTextureType_DIFFUSE, scene, true);

        opacity = loadMaterialTexture(material, aiTextureType_OPACITY, scene, false);

        aiColor4D color;
        bool hasBaseColorAlpha = false;
        if (aiGetMaterialColor(material, AI_MATKEY_BASE_COLOR, &color) == AI_SUCCESS)
        {
            tint = glm::vec3(color.r, color.g, color.b);
            opacityValue = color.a;
            hasBaseColorAlpha = true;
        }
        else if (aiGetMaterialColor(material, AI_MATKEY_COLOR_DIFFUSE, &color) == AI_SUCCESS)
        {
            tint = glm::vec3(color.r, color.g, color.b);
            opacityValue = color.a;
        }

        if (!hasBaseColorAlpha || opacityValue >= 0.999f)
        {
            float materialOpacity = 1.0f;
            if (material->Get(AI_MATKEY_OPACITY, materialOpacity) == AI_SUCCESS)
                opacityValue *= materialOpacity;
        }

        aiString matNameAi;
        std::string nameLower;
        if (material->Get(AI_MATKEY_NAME, matNameAi) == AI_SUCCESS)
            nameLower = toLower(matNameAi.C_Str());

        aiString alphaModeAi;
        std::string gltfAlphaMode;
        if (material->Get(AI_MATKEY_GLTF_ALPHAMODE, alphaModeAi) == AI_SUCCESS)
            gltfAlphaMode = alphaModeAi.C_Str();

        float gltfCutoff = 0.5f;
        material->Get(AI_MATKEY_GLTF_ALPHACUTOFF, gltfCutoff);

        const bool hasEmissive = (material->GetTextureCount(aiTextureType_EMISSIVE) > 0) ||
                                 (nameLower.find("flame") != std::string::npos);
        const bool isGlass = (nameLower.find("glass") != std::string::npos);
        const bool texHasAlpha = diffuse && diffuse->hasAlpha();

        if (nameLower.find("flame") != std::string::npos || (hasEmissive && gltfAlphaMode == "BLEND"))
        {
            materialMode = MaterialMode::EmissiveFlame;
            alphaCutoff = 0.02f;
            useLumaAlpha = diffuse && !texHasAlpha && !opacity;
            if (!diffuse)
            {
                aiColor4D emissiveColor;
                if (aiGetMaterialColor(material, AI_MATKEY_COLOR_EMISSIVE, &emissiveColor) == AI_SUCCESS &&
                    (emissiveColor.r > 0.01f || emissiveColor.g > 0.01f || emissiveColor.b > 0.01f))
                {
                    tint = glm::vec3(emissiveColor.r, emissiveColor.g, emissiveColor.b);
                }
            }
        }
        else if (isGlass || (gltfAlphaMode == "BLEND" && !diffuse && opacityValue < 0.99f))
        {
            materialMode = MaterialMode::Glass;
            alphaCutoff = 0.01f;
            useLumaAlpha = diffuse && !texHasAlpha && !opacity;
            if (!diffuse)
                opacityValue = std::min(opacityValue, 0.22f);
        }
        else if (gltfAlphaMode == "MASK" ||
                 gltfAlphaMode == "BLEND" ||
                 nameLower.find("fringe") != std::string::npos ||
                 nameLower.find("leaves") != std::string::npos)
        {
            materialMode = MaterialMode::Cutout;
            alphaCutoff = gltfCutoff;
            useLumaAlpha = diffuse && !texHasAlpha && !opacity;
        }
    }

    return Mesh(std::move(vertices),
                std::move(indices),
                std::move(diffuse),
                std::move(opacity),
                tint,
                opacityValue,
                materialMode,
                alphaCutoff,
                useLumaAlpha);
}

std::shared_ptr<Texture> Model::loadMaterialTexture(aiMaterial* material,
                                                    aiTextureType type,
                                                    const aiScene* scene,
                                                    bool srgb)
{
    if (material->GetTextureCount(type) == 0)
        return nullptr;

    aiString texturePath;
    if (material->GetTexture(type, 0, &texturePath) != AI_SUCCESS)
        return nullptr;

    const std::string pathString = texturePath.C_Str();
    if (pathString.empty())
        return nullptr;

    // Embedded texture (GLB/FBX).  Check GetEmbeddedTexture directly so
    // both "*0"-style indices and named GLB textures resolve cleanly.
    if (const aiTexture* embedded = scene->GetEmbeddedTexture(pathString.c_str()))
    {
        if (!embedded->pcData)
            return nullptr;

        if (embedded->mHeight == 0)
        {
            return Texture::fromMemory(reinterpret_cast<const unsigned char*>(embedded->pcData),
                                       static_cast<int>(embedded->mWidth),
                                       srgb);
        }

        std::vector<unsigned char> pixels(static_cast<std::size_t>(embedded->mWidth) *
                                          embedded->mHeight * 4);
        for (std::size_t i = 0; i < static_cast<std::size_t>(embedded->mWidth) * embedded->mHeight; ++i)
        {
            pixels[i * 4 + 0] = embedded->pcData[i].r;
            pixels[i * 4 + 1] = embedded->pcData[i].g;
            pixels[i * 4 + 2] = embedded->pcData[i].b;
            pixels[i * 4 + 3] = embedded->pcData[i].a;
        }

        return Texture::fromPixels(pixels.data(),
                                   static_cast<int>(embedded->mWidth),
                                   static_cast<int>(embedded->mHeight),
                                   srgb);
    }

    fs::path fullPath = fs::path(m_directory) / fs::path(pathString);
    if (!fs::exists(fullPath))
    {
        const fs::path alternative = fs::path(m_directory) / fs::path(pathString).filename();
        if (fs::exists(alternative))
            fullPath = alternative;
    }

    if (!fs::exists(fullPath))
    {
        std::cerr << "[Model] Texture not found: '" << fullPath.string() << "'\n";
        return nullptr;
    }

    return Texture::getOrLoad(fullPath.string(), srgb);
}
