#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "Model.h"

struct VecKey
{
    float time = 0.0f;
    glm::vec3 value = glm::vec3(0.0f);
};

struct QuatKey
{
    float time = 0.0f;
    glm::quat value = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
};

struct BoneChannel
{
    std::vector<VecKey> positions;
    std::vector<QuatKey> rotations;
};

// by7amel el animation mn Mixamo .fbx w by7sb el bone matrices kol frame
class SkeletalAnimator
{
public:
    SkeletalAnimator() = default;
    explicit SkeletalAnimator(const std::string& animPath);

    bool valid() const { return m_duration > 0.0f && !m_channels.empty(); }

    // bnadeeha kol frame bel wa2t (seconds) 3shan tedeena matrices el 3adm
    void evaluate(const Model& model,
                  float timeSeconds,
                  std::vector<glm::mat4>& outMatrices) const;

private:
    void load(const std::string& animPath);
    glm::vec3 samplePosition(const BoneChannel& channel, float animTick) const;
    glm::quat sampleRotation(const BoneChannel& channel, float animTick) const;

    void evaluateNode(const SkeletonNode& node,
                      const Model& model,
                      const glm::mat4& parentTransform,
                      float animTick,
                      float hipsScaleRatio,
                      std::vector<glm::mat4>& outMatrices) const;

    float m_duration = 0.0f;
    float m_ticksPerSecond = 30.0f;
    float m_animHipsBindY = 100.0f;
    std::unordered_map<std::string, BoneChannel> m_channels;
};
