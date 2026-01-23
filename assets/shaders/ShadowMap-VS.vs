#version 330 core

in vec3 aPosition;
in vec2 aTexCoords;
in vec3 aNormal;

uniform mat4 uProjection;
uniform mat4 uModel;
uniform mat4 uView;
                                       
void main()                             
{                                      
    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
}
