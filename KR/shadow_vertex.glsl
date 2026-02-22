#version 400
layout (location = 0) in vec3 vertex_position;

uniform mat4 lightSpaceMatrix;
uniform mat4 M;

void main()
{
    gl_Position = lightSpaceMatrix * M * vec4(vertex_position, 1.0);
}