#version 330 core

out vec4 FragColor;

in vec3 color;
in vec2 texCoord;
in vec3 normal;
in vec3 crntPos;
in mat3 TBN;

uniform sampler2D diffuse0;
uniform sampler2D metallic0;
uniform sampler2D roughness0;
uniform sampler2D normal0;

uniform vec4 lightColor;
uniform vec3 camPos;
uniform vec4 materialColor;

uniform float roughness;
uniform float metallic;

uniform int hasDiffuseTexture;
uniform int hasMetallicTexture;
uniform int hasRoughnessTexture;
uniform int hasNormalTexture;

uniform sampler2DShadow shadowMap;
uniform mat4 lightSpaceMatrix;
uniform vec3 lightDir;            // surface -> light, normalized
uniform float shadowTexelWorld;   // world-space size of one shadow texel
uniform sampler2D shadowDepth;    // same texture as shadowMap, compare off (unit 8)
uniform float lightTan;           // tan(light angular radius)
uniform float lightDepthRange;    // far - near of the light's ortho box, world units
uniform float orthoWidth;         // world width of the shadow map

uniform samplerCube irradianceMap;
uniform samplerCube prefilterMap;
uniform sampler2D   brdfLUT;
uniform float prefilterMaxLod;
uniform float envIntensity;

const float PI = 3.14159265359;

vec3 FresnelSchlickRoughness(float cosTheta, vec3 F0, float r)
{
    return F0 + (max(vec3(1.0 - r), F0) - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float IGN(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }

vec2 Vogel(int i, int n, float phi)
{
    float r = sqrt((float(i) + 0.5) / float(n));
    float t = float(i) * 2.399963 + phi;
    return r * vec2(cos(t), sin(t));
}

float ShadowVisibility(vec3 Ng, vec3 L)
{
    float NdotL = clamp(dot(Ng, L), 0.0, 1.0);
    vec3 pos = crntPos + Ng * shadowTexelWorld * 2.0 * (1.0 - NdotL);

    vec4 ls = lightSpaceMatrix * vec4(pos, 1.0);
    vec3 p = ls.xyz / ls.w * 0.5 + 0.5;
    if (p.z > 1.0) return 1.0;

    const int N = 32;
    float phi = IGN(gl_FragCoord.xy) * 6.2831853;   // per-pixel rotation hides banding
    float zRecv = p.z - 0.0005;

    // 1) blocker search over the widest possible penumbra
    float searchUV = clamp(zRecv * lightDepthRange * lightTan / orthoWidth, 0.0, 0.1);
    float blockerSum = 0.0;
    int blockers = 0;
    for (int i = 0; i < N; i++)
    {
        float d = texture(shadowDepth, p.xy + Vogel(i, N, phi) * searchUV).r;
        if (d < zRecv) { blockerSum += d; blockers++; }
    }
    if (blockers == 0) return 1.0;                  // nothing between us and the light

    // 2) penumbra width from blocker-receiver distance (ortho light => depth is linear)
    float avgBlocker = blockerSum / float(blockers);
    float penumbraUV = (zRecv - avgBlocker) * lightDepthRange * lightTan / orthoWidth;
    penumbraUV = max(penumbraUV, 3 / float(textureSize(shadowMap, 0).x));   // never sharper than ~1.5 texels

    // 3) variable-width PCF using the hardware compare sampler
    float sum = 0.0;
    for (int i = 0; i < N; i++)
        sum += texture(shadowMap, vec3(p.xy + Vogel(i, N, phi) * penumbraUV, zRecv));
    return sum / float(N);
}

// --------------------------------------------------
// Fresnel: Schlick approximation
// --------------------------------------------------
vec3 FresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(
        clamp(1.0 - cosTheta, 0.0, 1.0),
        5.0
    );
}

// --------------------------------------------------
// Normal Distribution: GGX / Trowbridge-Reitz
// --------------------------------------------------
float DistributionGGX(vec3 N, vec3 H, float roughnessValue)
{
    float a = roughnessValue * roughnessValue;
    float a2 = a * a;

    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float denominator =
        NdotH2 * (a2 - 1.0) + 1.0;

    denominator = PI * denominator * denominator;

    return a2 / max(denominator, 0.000001);
}

// --------------------------------------------------
// Geometry: Schlick-GGX
// --------------------------------------------------
float GeometrySchlickGGX(float NdotV, float roughnessValue)
{
    float r = roughnessValue + 1.0;
    float k = (r * r) / 8.0;

    float denominator = NdotV * (1.0 - k) + k;

    return NdotV / max(denominator, 0.000001);
}

// --------------------------------------------------
// Geometry: Smith
// --------------------------------------------------
float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughnessValue)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);

    float ggxV = GeometrySchlickGGX(NdotV, roughnessValue);
    float ggxL = GeometrySchlickGGX(NdotL, roughnessValue);

    return ggxV * ggxL;
}

// --------------------------------------------------
// Cook-Torrance PBR
// --------------------------------------------------
vec4 directionalLight()
{
    // Material values
    vec3 albedo = materialColor.rgb;

    if (hasDiffuseTexture == 1)
    {
        albedo *= texture(diffuse0, texCoord).rgb;
    }

    float metallicValue = metallic;
    float roughnessValue = roughness;

    if (hasMetallicTexture == 1)
        metallicValue *= texture(metallic0, texCoord).r;

    if (hasRoughnessTexture == 1)
        roughnessValue *= texture(roughness0, texCoord).r;

    metallicValue = clamp(metallicValue, 0.0, 1.0);
    roughnessValue = clamp(roughnessValue, 0.045, 1.0);

    // Surface directions
    vec3 N = normalize(normal);

    if (hasNormalTexture == 1)
    {
        // Convert sampled RGB from [0, 1] to [-1, 1].
        vec3 tangentNormal = texture(normal0, texCoord).rgb;
        tangentNormal = tangentNormal * 2.0 - 1.0;

        // Transform tangent-space normal into world space.
        N = normalize(TBN * tangentNormal);
    }

    vec3 V = normalize(camPos - crntPos);

    // Direction FROM the surface TOWARD the light
    vec3 L = normalize(lightDir);

    vec3 H = normalize(V + L);

    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);

    // Dielectric reflectance is approximately 0.04.
    // Metals use their base color as F0.
    vec3 F0 = mix(vec3(0.04), albedo, metallicValue);

    // Cook-Torrance BRDF components
    float D = DistributionGGX(N, H, roughnessValue);
    float G = GeometrySmith(N, V, L, roughnessValue);
    vec3 F = FresnelSchlick(max(dot(H, V), 0.0), F0);

    // Specular contribution
    vec3 numerator = D * G * F;

    float denominator = 4.0 * NdotV * NdotL + 0.0001;

    vec3 specular = numerator / denominator;

    // Energy-conserving diffuse contribution
    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;

    // Metals do not have a diffuse component.
    kD *= 1.0 - metallicValue;

    vec3 diffuse = kD * albedo / PI;

    // Direct lighting
    vec3 radiance = lightColor.rgb;

    // ---- IBL ambient ----
vec3 R   = reflect(-V, N);
vec3 Fr  = FresnelSchlickRoughness(NdotV, F0, roughnessValue);
vec3 kD_ibl = (1.0 - Fr) * (1.0 - metallicValue);

vec3 diffuseIBL = texture(irradianceMap, N).rgb * albedo * kD_ibl;

vec3 prefiltered = textureLod(prefilterMap, R, roughnessValue * prefilterMaxLod).rgb;
vec2 brdf = texture(brdfLUT, vec2(NdotV, roughnessValue)).rg;
vec3 specularIBL = prefiltered * (Fr * brdf.x + brdf.y);

vec3 ambient = (diffuseIBL + specularIBL) * envIntensity;   // multiply by AO here later

    float visibility = ShadowVisibility(normalize(normal), L);   // geometric normal, not the normal-mapped N
    
    vec3 outgoingLight = ambient + (diffuse + specular) * radiance * NdotL * visibility;

    return vec4(outgoingLight, materialColor.a);
}

uniform float exposure = 1.0;

// Reinhard: simple, safe default
vec3 ToneMapReinhard(vec3 c)
{
    return c / (c + vec3(1.0));
}

// ACES (Narkowicz fit)
vec3 ToneMapACES(vec3 x)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main()
{
    vec4 result = directionalLight();

    vec3 color = max(result.rgb, vec3(0.0));

    // Exposure
    color *= exposure;

    // Tone map (HDR -> [0,1])
    color = ToneMapACES(color);   // or ToneMapReinhard(color)

    // Gamma correction (linear -> display)
    color = pow(color, vec3(1.0 / 2.2));

    FragColor = vec4(color, result.a);
}