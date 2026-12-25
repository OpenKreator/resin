#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 3) in vec2 aUV;
layout (location = 4) in vec3 aTangent;
layout (location = 5) in vec3 aBitangent;

uniform mat4 model;
uniform mat4 camMatrix;

out vec3 normal;
out vec3 tangent;
out vec3 bitangent;
out vec2 uv;

void main()
{
    mat3 m = mat3(model);   // assumes uniform scale
    normal = m * aNormal;
    tangent = m * aTangent;
    bitangent = m * aBitangent;
    uv = aUV;
    gl_Position = camMatrix * model * vec4(aPos, 1.0);
}
