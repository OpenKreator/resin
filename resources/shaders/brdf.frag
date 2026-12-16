#version 330 core
out vec2 FragColor;
in vec2 uv;
const float PI = 3.14159265359;

float RadicalInverse(uint bits)
{
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return float(bits) * 2.3283064365386963e-10;
}
vec2 Hammersley(uint i, uint N) { return vec2(float(i) / float(N), RadicalInverse(i)); }

vec3 ImportanceSampleGGX(vec2 Xi, vec3 N, float r)
{
    float a = r * r;
    float phi = 2.0 * PI * Xi.x;
    float cosT = sqrt((1.0 - Xi.y) / (1.0 + (a * a - 1.0) * Xi.y));
    float sinT = sqrt(1.0 - cosT * cosT);
    vec3 H = vec3(cos(phi) * sinT, sin(phi) * sinT, cosT);
    vec3 up = abs(N.z) < 0.999 ? vec3(0, 0, 1) : vec3(1, 0, 0);
    vec3 T = normalize(cross(up, N));
    vec3 B = cross(N, T);
    return normalize(T * H.x + B * H.y + N * H.z);
}

// NOTE: k for IBL is a/2, NOT the (r+1)^2/8 used for direct lights in default.frag
float GeometrySchlickGGX(float NdotV, float r)
{
    float k = (r * r) / 2.0;
    return NdotV / (NdotV * (1.0 - k) + k);
}

void main()
{
    float NdotV = max(uv.x, 0.001);
    float rough = uv.y;
    vec3 V = vec3(sqrt(1.0 - NdotV * NdotV), 0.0, NdotV);
    vec3 N = vec3(0.0, 0.0, 1.0);
    float A = 0.0, B = 0.0;
    const uint SAMPLES = 1024u;
    for (uint i = 0u; i < SAMPLES; ++i)
    {
        vec3 H = ImportanceSampleGGX(Hammersley(i, SAMPLES), N, rough);
        vec3 L = normalize(2.0 * dot(V, H) * H - V);
        float NdotL = max(L.z, 0.0), NdotH = max(H.z, 0.0), VdotH = max(dot(V, H), 0.0);
        if (NdotL > 0.0)
        {
            float G = GeometrySchlickGGX(NdotV, rough) * GeometrySchlickGGX(NdotL, rough);
            float Gvis = (G * VdotH) / (NdotH * NdotV);
            float Fc = pow(1.0 - VdotH, 5.0);
            A += (1.0 - Fc) * Gvis;
            B += Fc * Gvis;
        }
    }
    FragColor = vec2(A, B) / float(SAMPLES);
}