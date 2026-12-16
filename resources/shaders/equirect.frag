#version 330 core
out vec4 FragColor;
in vec3 localPos;
uniform sampler2D equirect;
void main()
{
    vec3 d = normalize(localPos);
    vec2 uv = vec2(atan(d.z, d.x), asin(d.y)) * vec2(0.1591549, 0.3183099) + 0.5;
    uv.y = 1.0 - uv.y;                      // stb loads row 0 = top of image
    FragColor = vec4(texture(equirect, uv).rgb, 1.0);
}