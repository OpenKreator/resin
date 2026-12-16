#version 330 core
out vec4 FragColor;
in vec3 localPos;

uniform samplerCube environmentMap;
uniform float bgIntensity = 1.0;   // brightness of the background only
uniform float bgBlur      = 0.0;   // 0 = sharp, 1 = very blurry
uniform float bgOpacity   = 1.0;   // 1 = full HDRI, 0 = solid bgColor
uniform vec3  bgColor     = vec3(0.0);
uniform float bgMaxLod    = 8.0;   // mip count of the env cubemap - 1 (about 10 at 1024)

vec3 ToneMapACES(vec3 x)
{
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main()
{
    vec3 c = textureLod(environmentMap, normalize(localPos), bgBlur * bgMaxLod).rgb;
    c *= bgIntensity;
    c = mix(bgColor, c, bgOpacity);          // fade toward a flat color, in linear space
    c = pow(ToneMapACES(c), vec3(1.0 / 2.2));
    FragColor = vec4(c, 1.0);
}