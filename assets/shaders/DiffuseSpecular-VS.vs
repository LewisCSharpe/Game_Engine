#version 330 core

in vec3 aPosition;
in vec2 aTexCoords;
in vec3 aNormal;

uniform mat4 uProjection;
uniform mat4 uModel;
uniform mat4 uView;
uniform int uShadowLightCount;  // Number of shadow-casting lights
                                       
out vec2 vTexCoord;
out vec3 vNormal;
out vec3 vFragPos;  // Fragment position in world space
                                       
void main()                             
{                                      
    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
    vTexCoord = aTexCoords;
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vFragPos = vec3(uModel * vec4(aPosition, 1.0));
}                                     