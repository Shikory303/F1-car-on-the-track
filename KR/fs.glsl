#version 400
in vec3 color;
in vec2 texcoord;
in vec3 FragPos;
in vec3 Normal;
in vec4 FragPosLightSpace;

uniform vec3 matAmbient;
uniform vec3 matDiffuse;
uniform vec3 matSpecular;
uniform float matShininess;

uniform sampler2D texture_sampler;
uniform bool use_texture;

uniform vec3 globalLightPos;
uniform vec3 globalViewPos;
uniform vec3 globalLightColor;
uniform float globalAmbientStrength;
uniform float globalSpecularStrength;

uniform sampler2D shadowMap;

out vec4 frag_color;

float ShadowCalculation(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir)
{
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
    
    if(projCoords.z > 1.0 || projCoords.x < 0.0 || projCoords.x > 1.0 || projCoords.y < 0.0 || projCoords.y > 1.0)
        return 0.0;
    
    float closestDepth = texture(shadowMap, projCoords.xy).r;
    float currentDepth = projCoords.z;
    
    float cosTheta = clamp(dot(normal, lightDir), 0.0, 1.0);
    float bias = 0.00005 * tan(acos(cosTheta));
    bias = clamp(bias, 0.001, 0.01);
    
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for(int x = -2; x <= 2; ++x) {
        for(int y = -2; y <= 2; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r; 
            shadow += currentDepth - bias > pcfDepth ? 1.0 : 0.0;        
        }    
    }
    shadow /= 25.0;
    
    return shadow;
}
void main() {
    vec3 objectColor;
    
    if (use_texture) {
        vec4 texColor = texture(texture_sampler, texcoord);
        objectColor = texColor.rgb;
    } else {
        objectColor = matDiffuse;
        objectColor = clamp(objectColor, 0.0, 1.0);
    }

    vec3 ambient = globalAmbientStrength * globalLightColor * matAmbient;
    
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(globalLightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);

    vec3 diffuse = diff * globalLightColor * matDiffuse;

    vec3 viewDir = normalize(globalViewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);

    float spec = pow(max(dot(viewDir, reflectDir), 0.0), matShininess);

    vec3 specular = globalSpecularStrength * spec * globalLightColor * matSpecular;
    
    float shadow = ShadowCalculation(FragPosLightSpace, norm, lightDir);
    vec3 lighting = (ambient + (1.0 - shadow) * (diffuse + specular)) * objectColor;
    
    frag_color = vec4(lighting, 1.0);
}