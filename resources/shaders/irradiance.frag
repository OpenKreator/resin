#version 330 core
out vec4 FragColor;
in vec3 localPos;
uniform samplerCube environmentMap;
const float PI = 3.14159265359;
void main()
{
    vec3 N = normalize(localPos);
    vec3 up = abs(N.y) < 0.999 ? vec3(0, 1, 0) : vec3(0, 0, 1);
    vec3 right = normalize(cross(up, N));
    up = normalize(cross(N, right));

    vec3 sum = vec3(0.0);
    float count = 0.0;
    const float delta = 0.025;
    for (float phi = 0.0; phi < 2.0 * PI; phi += delta)
        for (float theta = 0.0; theta < 0.5 * PI; theta += delta)
        {
            vec3 t = vec3(sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta));
            vec3 s = t.x * right + t.y * up + t.z * N;
            sum += texture(environmentMap, s).rgb * cos(theta) * sin(theta);
            count += 1.0;
        }
    FragColor = vec4(PI * sum / count, 1.0);
}