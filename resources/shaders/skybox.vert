#version 330 core
layout (location = 0) in vec3 aPos;
out vec3 localPos;
uniform mat4 projection;
uniform mat4 view;
void main()
{
    localPos = aPos;
    vec4 clip = projection * mat4(mat3(view)) * vec4(aPos, 1.0);   // strip translation
    gl_Position = clip.xyww;                                       // depth = 1.0, always behind
}