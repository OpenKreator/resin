#version 330 core

out vec4 FragColor;

in vec3 color;
in vec2 texCoord;
in vec3 normal;
in vec3 crntPos;

uniform sampler2D diffuse0;
uniform sampler2D metallic0; // Not hooked up
uniform sampler2D roughness0;

uniform vec4 lightColor;
uniform vec3 lightPos;
uniform vec3 camPos;
uniform vec4 materialColor;

uniform float roughness;
uniform float metallic;

uniform int hasDiffuseTexture;
uniform int hasRoughnessTexture;
uniform int hasMetallicTexture;

vec4 directionalLight()
{
    float ambient = 0.20f;

    vec3 norm = normalize(normal);
    vec3 lightDirection = normalize(vec3(1.0f, 1.0f, 0.0f));

    float diffuse = max(dot(norm, lightDirection), 0.0f);

    vec3 viewDirection = normalize(camPos - crntPos);
    vec3 reflectionDirection = reflect(-lightDirection, norm);

    float r = clamp(roughness, 0.0, 1.0);

    // Smooth surface = tight highlight.
    // Rough surface = broad highlight.
    float shininess = mix(256.0, 2.0, r * r);

    float specAmount = pow(
        max(dot(viewDirection, reflectionDirection), 0.0),
        shininess
    );

    float specularStrength = 0.5f;
    float specular = specAmount * specularStrength;

    // Base color
    vec4 albedo = materialColor;

    if (hasDiffuseTexture == 1)
    {
        albedo *= texture(diffuse0, texCoord);
    }

    vec3 lighting =
        albedo.rgb * (diffuse + ambient)
        + vec3(specular);

    return vec4(lighting * lightColor.rgb, albedo.a * lightColor.a);
}

void main(){
    //FragColor = texture(diffuse0, texCoord);
    FragColor = directionalLight();
}