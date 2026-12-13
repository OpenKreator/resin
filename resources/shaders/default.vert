#version 330 core

layout (location=0) in vec3 aPos;
layout (location=1) in vec3 aNormal;
layout (location=2) in vec3 aColor;
layout (location=3) in vec2 aTex;
layout (location=4) in vec3 aTangent;
layout (location=5) in vec3 aBitangent;

out vec3 crntPos;
out vec3 color;
out vec3 normal;
out vec2 texCoord;
out mat3 TBN;

uniform mat4 camMatrix;
uniform mat4 model;

void main()
{
    vec4 worldPos = model * vec4(aPos, 1.0);

    crntPos = worldPos.xyz;
    gl_Position = camMatrix * worldPos;

    mat3 normalMatrix = mat3(transpose(inverse(model)));

    vec3 N = normalize(normalMatrix * aNormal);

    // Transform tangent into world space.
    vec3 T = normalize(mat3(model) * aTangent);

    // Ensure tangent is perpendicular to the normal.
    T = normalize(T - dot(T, N) * N);

    // Transform bitangent to determine the correct handedness.
    vec3 B = normalize(mat3(model) * aBitangent);

    float handedness =
        sign(dot(cross(N, T), B));

    B = normalize(cross(N, T)) * handedness;

    TBN = mat3(T, B, N);

    normal = N;
    color = aColor;
    texCoord = aTex;
}