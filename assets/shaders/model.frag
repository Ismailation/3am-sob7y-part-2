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
uniform vec3 uPointLightPos;
uniform vec3 uPointLightColor;
uniform vec3 uSpotLightPos;
uniform vec3 uSpotLightDir;
uniform vec3 uSpotLightColor;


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
    if (!gl_FrontFacing)
        normal = -normal;
    vec3 toLight = normalize(-uLightDirection);
    float diffuse = max(dot(normal, toLight), 0.0);

    vec3 lit = albedo * (uAmbientColor + uLightColor * diffuse);
      
    vec3 pointDir = normalize(uPointLightPos - vWorldPosition);
    float pointDiff = max(dot(normal, pointDir), 0.0);
    float dist = length(uPointLightPos - vWorldPosition);
    float att = 1.0 / (1.0 + 0.14 * dist + 0.07 * dist * dist);
    lit += albedo * uPointLightColor * pointDiff * att;

    vec3 spotDir = normalize(uSpotLightPos - vWorldPosition);
    float spotDiff = max(dot(normal, spotDir), 0.0);
    float theta = dot(spotDir, normalize(-uSpotLightDir));
    float inner = cos(radians(15.0));
    float outer = cos(radians(25.0));
    float spotIntensity = clamp((theta - outer) / (inner - outer), 0.0, 1.0);
    float spotDist = length(uSpotLightPos - vWorldPosition);
    float spotAtt = 1.0 / (1.0 + 0.14 * spotDist + 0.07 * spotDist * spotDist);
    lit += albedo * uSpotLightColor * spotDiff * spotIntensity * spotAtt;

    
    // Textures are sampled as sRGB, so convert the final result back
    // to sRGB for the default framebuffer.
    FragColor = vec4(pow(lit, vec3(1.0 / 2.2)), alpha);
}
