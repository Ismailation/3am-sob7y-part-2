#version 330 core

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vTexCoord;

uniform sampler2D uTexture;
uniform sampler2D uOpacityMap;
uniform bool uHasOpacityMap;

uniform vec3  uTint;
uniform float uOpacity;
uniform vec2  uUVScale;

// Part 1 uses one simple directional light + ambient.  Part 3 will
// extend this shader with the required point/spot lights.
uniform vec3 uLightDirection;   // direction the light travels
uniform vec3 uLightColor;
uniform vec3 uAmbientColor;

out vec4 FragColor;

void main()
{
    vec2 uv = vTexCoord * uUVScale;

    vec4 baseColor = texture(uTexture, uv);
    float alpha = baseColor.a;

    if (uHasOpacityMap)
        alpha *= texture(uOpacityMap, uv).r;

    alpha *= uOpacity;
    if (alpha < 0.25)
        discard;

    vec3 albedo = baseColor.rgb * uTint;

    vec3 normal = normalize(vNormal);
    vec3 toLight = normalize(-uLightDirection);
    float diffuse = max(dot(normal, toLight), 0.0);

    vec3 lit = albedo * (uAmbientColor + uLightColor * diffuse);

    // Textures are sampled as sRGB, so convert the final result back
    // to sRGB for the default framebuffer.
    FragColor = vec4(pow(lit, vec3(1.0 / 2.2)), alpha);
}
