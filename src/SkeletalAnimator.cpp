#include "SkeletalAnimator.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#include <assimp/Importer.hpp>
#include <assimp/config.h>
#include <assimp/scene.h>
#include <glm/gtc/matrix_transform.hpp>

namespace
{
float computeSkeletonLegLen(const SkeletonNode& node)
{
    float sum = 0.0f;
    if (node.normalizedName == "LeftLeg" || node.normalizedName == "LeftFoot")
        sum += glm::length(node.bindPos);

    for (const SkeletonNode& child : node.children)
        sum += computeSkeletonLegLen(child);
    return sum;
}

float computeAiLegLen(const aiNode* node)
{
    if (!node)
        return 0.0f;

    float sum = 0.0f;
    const std::string norm = Model::normalizeBoneName(node->mName.C_Str());
    if (norm == "LeftLeg" || norm == "LeftFoot")
    {
        aiVector3D s, p;
        aiQuaternion r;
        node->mTransformation.Decompose(s, r, p);
        sum += glm::length(glm::vec3(p.x, p.y, p.z));
    }

    for (unsigned int i = 0; i < node->mNumChildren; ++i)
        sum += computeAiLegLen(node->mChildren[i]);
    return sum;
}
} // namespace

SkeletalAnimator::SkeletalAnimator(const std::string& animPath)
{
    load(animPath);
}

void SkeletalAnimator::load(const std::string& animPath)
{
    Assimp::Importer importer;
    importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);

    const aiScene* scene = importer.ReadFile(animPath, 0);
    if (!scene || !scene->HasAnimations())
    {
        std::cerr << "[SkeletalAnimator] Could not load animation '" << animPath << "'\n";
        return;
    }

    const aiAnimation* anim = scene->mAnimations[0];
    m_duration = static_cast<float>(anim->mDuration);
    m_ticksPerSecond = (anim->mTicksPerSecond > 0.0)
                           ? static_cast<float>(anim->mTicksPerSecond)
                           : 30.0f;

    const float legLen = computeAiLegLen(scene->mRootNode);
    if (legLen > 0.001f)
        m_animHipsBindY = legLen;

    for (unsigned int i = 0; i < anim->mNumChannels; ++i)
    {
        const aiNodeAnim* ch = anim->mChannels[i];
        const std::string norm = Model::normalizeBoneName(ch->mNodeName.C_Str());

        BoneChannel out;
        out.positions.reserve(ch->mNumPositionKeys);
        for (unsigned int k = 0; k < ch->mNumPositionKeys; ++k)
        {
            const aiVectorKey& key = ch->mPositionKeys[k];
            out.positions.push_back({
                static_cast<float>(key.mTime),
                glm::vec3(key.mValue.x, key.mValue.y, key.mValue.z)
            });
        }

        out.rotations.reserve(ch->mNumRotationKeys);
        for (unsigned int k = 0; k < ch->mNumRotationKeys; ++k)
        {
            const aiQuatKey& key = ch->mRotationKeys[k];
            out.rotations.push_back({
                static_cast<float>(key.mTime),
                glm::normalize(glm::quat(key.mValue.w, key.mValue.x, key.mValue.y, key.mValue.z))
            });
        }

        m_channels[norm] = std::move(out);
    }

    std::cout << "  [Animation] Loaded '" << animPath << "' ("
              << m_channels.size() << " channels, "
              << (m_duration / m_ticksPerSecond) << "s)\n";
}

glm::vec3 SkeletalAnimator::samplePosition(const BoneChannel& channel, float animTick) const
{
    if (channel.positions.empty())
        return glm::vec3(0.0f);
    if (channel.positions.size() == 1)
        return channel.positions[0].value;

    for (std::size_t i = 0; i + 1 < channel.positions.size(); ++i)
    {
        if (animTick < channel.positions[i + 1].time)
        {
            const float dt = channel.positions[i + 1].time - channel.positions[i].time;
            const float f = (dt > 0.0001f)
                                ? glm::clamp((animTick - channel.positions[i].time) / dt, 0.0f, 1.0f)
                                : 0.0f;
            return glm::mix(channel.positions[i].value, channel.positions[i + 1].value, f);
        }
    }
    return channel.positions.back().value;
}

glm::quat SkeletalAnimator::sampleRotation(const BoneChannel& channel, float animTick) const
{
    if (channel.rotations.empty())
        return glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    if (channel.rotations.size() == 1)
        return channel.rotations[0].value;

    for (std::size_t i = 0; i + 1 < channel.rotations.size(); ++i)
    {
        if (animTick < channel.rotations[i + 1].time)
        {
            const float dt = channel.rotations[i + 1].time - channel.rotations[i].time;
            const float f = (dt > 0.0001f)
                                ? glm::clamp((animTick - channel.rotations[i].time) / dt, 0.0f, 1.0f)
                                : 0.0f;
            return glm::normalize(glm::slerp(channel.rotations[i].value, channel.rotations[i + 1].value, f));
        }
    }
    return channel.rotations.back().value;
}

void SkeletalAnimator::evaluate(const Model& model,
                                float timeSeconds,
                                std::vector<glm::mat4>& outMatrices) const
{
    const int count = (std::min)(model.boneCount(), Model::MAX_BONES);
    outMatrices.assign(static_cast<std::size_t>(count), glm::mat4(1.0f));
    if (!valid() || !model.hasSkeleton() || count <= 0)
        return;

    const float animTick = std::fmod((std::max)(0.0f, timeSeconds) * m_ticksPerSecond, m_duration);

    const float charLegLen = computeSkeletonLegLen(model.skeletonRoot());
    const float hipsScaleRatio = (charLegLen > 0.001f && m_animHipsBindY > 0.001f)
                                     ? (charLegLen / m_animHipsBindY)
                                     : 1.0f;

    evaluateNode(model.skeletonRoot(), model, glm::mat4(1.0f), animTick, hipsScaleRatio, outMatrices);
}

void SkeletalAnimator::evaluateNode(const SkeletonNode& node,
                                    const Model& model,
                                    const glm::mat4& parentTransform,
                                    float animTick,
                                    float hipsScaleRatio,
                                    std::vector<glm::mat4>& outMatrices) const
{
    glm::mat4 localTransform = node.bindTransform;

    const auto chIt = m_channels.find(node.normalizedName);
    if (chIt != m_channels.end())
    {
        const BoneChannel& ch = chIt->second;
        const glm::quat rot = sampleRotation(ch, animTick);

        glm::vec3 pos = node.bindPos;
        if (node.normalizedName == "Hips" && !ch.positions.empty())
        {
            const glm::vec3 animPos = samplePosition(ch, animTick);
            // Keep Hips horizontally centered (in-place) while retargeting vertical crawl height.
            pos = glm::vec3(0.0f, animPos.y * hipsScaleRatio, 0.0f);
        }

        localTransform = glm::translate(glm::mat4(1.0f), pos) *
                         glm::mat4_cast(rot) *
                         glm::scale(glm::mat4(1.0f), node.bindScale);
    }

    const glm::mat4 globalTransform = parentTransform * localTransform;

    const auto boneIt = model.boneInfoMap().find(node.normalizedName);
    if (boneIt != model.boneInfoMap().end())
    {
        const int id = boneIt->second.id;
        if (id >= 0 && id < static_cast<int>(outMatrices.size()))
            outMatrices[static_cast<std::size_t>(id)] = globalTransform * boneIt->second.offset;
    }

    for (const SkeletonNode& child : node.children)
        evaluateNode(child, model, globalTransform, animTick, hipsScaleRatio, outMatrices);
}
