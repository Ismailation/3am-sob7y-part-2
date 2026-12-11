#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in ivec4 aBoneIds;
layout (location = 4) in vec4 aBoneWeights;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat3 uNormalMatrix;

const int MAX_BONES = 100;
uniform bool uUseSkinning;
uniform mat4 uBoneMatrices[MAX_BONES];

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vTexCoord;

void main()
{
    vec4 localPos = vec4(aPosition, 1.0);
    vec3 localNormal = aNormal;

    if (uUseSkinning)
    {
        mat4 skinMat = mat4(0.0);
        float totalWeight = 0.0;
        for (int i = 0; i < 4; ++i)
        {
            int id = aBoneIds[i];
            float w = aBoneWeights[i];
            if (id >= 0 && id < MAX_BONES && w > 0.0)
            {
                skinMat += uBoneMatrices[id] * w;
                totalWeight += w;
            }
        }
        if (totalWeight > 0.0001)
        {
            skinMat /= totalWeight;
            localPos = skinMat * localPos;
            localNormal = mat3(skinMat) * localNormal;
        }
    }

    vec4 worldPosition = uModel * localPos;

    vWorldPosition = worldPosition.xyz;
    vNormal        = normalize(uNormalMatrix * localNormal);
    vTexCoord      = aTexCoord;

    gl_Position = uProjection * uView * worldPosition;
}
