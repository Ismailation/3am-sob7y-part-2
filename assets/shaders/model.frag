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
uniform int   uMaterialMode; // 0=Opaque, 1=Cutout, 2=Glass, 3=EmissiveFlame
uniform float uAlphaCutoff;
uniform bool  uUseLumaAlpha;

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
uniform vec3  uCameraPos;
uniform float uFogDensity;
uniform vec3  uFogColor;


out vec4 FragColor;

void main()
{
    vec2 uv = vTexCoord * uUVScale;

    vec4 baseColor = texture(uTexture, uv);
    float alpha = baseColor.a;

    if (uHasOpacityMap)
        alpha *= texture(uOpacityMap, uv).r;

    alpha *= uOpacity;
    vec3 albedo = baseColor.rgb * uTint;
    float maxCh = max(baseColor.r, max(baseColor.g, baseColor.b));

    if (uMaterialMode == 1)
    {
        if (uUseLumaAlpha)
        {
            if (maxCh < 0.008)
                discard;
        }
        else if (alpha < uAlphaCutoff)
        {
            discard;
        }
    }
    else if (uMaterialMode == 3)
    {
        if (uUseLumaAlpha)
            alpha = clamp(sqrt(max(maxCh, 0.0)) * 1.4, 0.0, 1.0) * uOpacity;
        if (alpha < uAlphaCutoff)
            discard;

        vec3 flameLit = max(albedo * 1.6, vec3(0.0));
        FragColor = vec4(pow(flameLit, vec3(1.0 / 2.2)), alpha);
        return;
    }
    else if (uMaterialMode == 2)
    {
        if (uUseLumaAlpha)
        {
            float opaquePart = smoothstep(0.05, 0.15, maxCh);
            vec3 glassTint = vec3(0.75, 0.85, 0.90) * uTint;
            albedo = mix(glassTint, albedo, opaquePart);
            alpha = mix(0.18, 0.95, opaquePart) * uOpacity;
        }
        if (alpha < uAlphaCutoff)
            discard;
    }
    else
    {
        if (alpha < uAlphaCutoff)
            discard;
    }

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

    
    /* el fog bta3 el horror mode (uFogDensity byegy mn HorrorSettings f HorrorSystem.h) */
    if (uFogDensity > 0.0001)
    {
        float camDist = length(uCameraPos - vWorldPosition);
        float fogFactor = clamp(exp(-(camDist * uFogDensity) * (camDist * uFogDensity)), 0.0, 1.0);
        lit = mix(uFogColor, lit, fogFactor);
    }

    // Textures are sampled as sRGB, so convert the final result back
    // to sRGB for the default framebuffer.
    FragColor = vec4(pow(max(lit, vec3(0.0)), vec3(1.0 / 2.2)), alpha);
}
