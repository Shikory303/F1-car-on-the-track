#version 400
in vec3 vertex_position;
in vec3 vertex_color;
in vec2 vertex_texcoord;
in vec3 vertex_normal;

uniform mat4 M;
uniform mat4 V;
uniform mat4 P;
uniform mat4 lightSpaceMatrix;

uniform vec3 materialAmbient;
uniform vec3 materialDiffuse;
uniform vec3 materialSpecular;
uniform float materialShininess;

out vec3 color;
out vec2 texcoord;
out vec3 FragPos;
out vec3 Normal;
out vec4 FragPosLightSpace;

void main () {
    color = vertex_color;
    texcoord = vertex_texcoord;
    
    FragPos = vec3(M * vec4(vertex_position, 1.0));
    Normal = mat3(transpose(inverse(M))) * vertex_normal;
    FragPosLightSpace = lightSpaceMatrix * vec4(FragPos, 1.0);
    
    gl_Position = P * V * M * vec4(vertex_position, 1.0);
}