#include "Model.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <utility>

#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/postprocess.h>

namespace fs = std::filesystem;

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
        aiProcess_FlipUVs |
        aiProcess_GenSmoothNormals |
        aiProcess_JoinIdenticalVertices);

    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode)
        throw std::runtime_error("Assimp could not load '" + path + "': " + importer.GetErrorString());

    processNode(scene->mRootNode, scene);

    if (m_meshes.empty())
        throw std::runtime_error("Model has no meshes: " + path);
}

void Model::draw(Shader& shader, const glm::mat4& modelMatrix, const glm::vec3& tint) const
{
    for (const Mesh& mesh : m_meshes)
        mesh.draw(shader, modelMatrix, glm::vec2(1.0f), tint);
}

void Model::processNode(aiNode* node, const aiScene* scene)
{
    for (unsigned int i = 0; i < node->mNumMeshes; ++i)
    {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        m_meshes.push_back(processMesh(mesh, scene));
    }

    for (unsigned int i = 0; i < node->mNumChildren; ++i)
        processNode(node->mChildren[i], scene);
}

Mesh Model::processMesh(aiMesh* mesh, const aiScene* scene)
{
    std::vector<Vertex> vertices;
    vertices.reserve(mesh->mNumVertices);

    for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
    {
        Vertex vertex{};

        vertex.position = glm::vec3(mesh->mVertices[i].x,
                                    mesh->mVertices[i].y,
                                    mesh->mVertices[i].z);

        if (mesh->mNormals)
        {
            vertex.normal = glm::vec3(mesh->mNormals[i].x,
                                      mesh->mNormals[i].y,
                                      mesh->mNormals[i].z);
        }
        else
        {
            vertex.normal = glm::vec3(0.0f, 1.0f, 0.0f);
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

    if (mesh->mMaterialIndex < scene->mNumMaterials)
    {
        aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

        diffuse = loadMaterialTexture(material, aiTextureType_BASE_COLOR, scene, true);
        if (!diffuse)
            diffuse = loadMaterialTexture(material, aiTextureType_DIFFUSE, scene, true);

        opacity = loadMaterialTexture(material, aiTextureType_OPACITY, scene, false);

        aiColor4D color;
        if (aiGetMaterialColor(material, AI_MATKEY_BASE_COLOR, &color) == AI_SUCCESS)
        {
            tint = glm::vec3(color.r, color.g, color.b);
            opacityValue = color.a;
        }
        else if (aiGetMaterialColor(material, AI_MATKEY_COLOR_DIFFUSE, &color) == AI_SUCCESS)
        {
            tint = glm::vec3(color.r, color.g, color.b);
            opacityValue = color.a;
        }

        float materialOpacity = 1.0f;
        if (material->Get(AI_MATKEY_OPACITY, materialOpacity) == AI_SUCCESS)
            opacityValue *= materialOpacity;

    }

    return Mesh(std::move(vertices),
                std::move(indices),
                std::move(diffuse),
                std::move(opacity),
                tint,
                opacityValue);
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

    // Embedded texture (FBX/GLB).  Compressed data has mHeight == 0 and
    // mWidth holds the byte count.
    if (pathString[0] == '*')
    {
        const aiTexture* embedded = scene->GetEmbeddedTexture(pathString.c_str());
        if (!embedded || !embedded->pcData)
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
