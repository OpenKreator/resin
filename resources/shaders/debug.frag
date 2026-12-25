#version 330 core
in vec3 normal;
in vec3 tangent;
in vec3 bitangent;
in vec2 uv;
out vec4 FragColor;

uniform int viewMode;   // must match the ViewMode enum in glwidget.h

uniform vec4 materialColor;
uniform float roughness;

uniform sampler2D diffuse0;
uniform sampler2D roughness0;
uniform sampler2D normal0;

uniform int hasDiffuseTexture;
uniform int hasRoughnessTexture;
uniform int hasNormalTexture;

// Anti-aliased black and white checker
vec3 uvChecker()
{
    vec2 p = uv * 8.0;
    vec2 w = fwidth(p) + 0.0001;
    vec2 i = 2.0 * (abs(fract((p - 0.5 * w) * 0.5) - 0.5)
                  - abs(fract((p + 0.5 * w) * 0.5) - 0.5)) / w;
    float c = mix(0.04, 0.9, 0.5 - 0.5 * i.x * i.y);

    float light = 0.5 + 0.5 * max(dot(normalize(normal), normalize(vec3(0.4, 0.8, 0.6))), 0.0);
    return vec3(c * light);
}

// World-space normal, including the normal map if there is one
vec3 worldNormal()
{
    vec3 n = normalize(normal);
    if (hasNormalTexture == 1 && dot(tangent, tangent) > 0.0 && dot(bitangent, bitangent) > 0.0)
    {
        mat3 tbn = mat3(normalize(tangent), normalize(bitangent), n);
        n = normalize(tbn * (texture(normal0, uv).rgb * 2.0 - 1.0));
    }
    return n * 0.5 + 0.5;
}

void main()
{
    vec3 color = vec3(1.0, 0.0, 1.0);   // magenta = unhandled mode

    if (viewMode == 1)
        color = uvChecker();
    else if (viewMode == 2)
        color = worldNormal();
    else if (viewMode == 3)
        color = hasDiffuseTexture == 1 ? texture(diffuse0, uv).rgb : materialColor.rgb;
    else if (viewMode == 4)
        color = vec3(hasRoughnessTexture == 1 ? texture(roughness0, uv).r : roughness);

    FragColor = vec4(color, 1.0);
}
