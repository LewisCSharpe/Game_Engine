#version 330 core

in vec3 aPosition;
in vec2 aTexCoords;

out vec2 vTexCoord;
out float vTime;
out float vSideScroll;

uniform mat4 uProjection;
uniform mat4 uModel;
uniform mat4 uView;

uniform float uTime;
uniform float uSideScroll;

void main() 
{
    vTexCoord = aTexCoords;
    vTime = uTime;
    vSideScroll = uSideScroll;

    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
}