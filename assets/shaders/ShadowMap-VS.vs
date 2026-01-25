#version 330 core

in vec3 aPosition;
in vec2 aTexCoords;  // Texture coordinates for alpha testing

uniform mat4 uProjection;
uniform mat4 uModel;
uniform mat4 uView;

out vec4 vFragPos;  // Fragment position in world space
out vec2 vTexCoord;  // Texture coordinates for fragment shader
                                       
void main()                             
{                                      
    vec4 worldPos = uModel * vec4(aPosition, 1.0);
    gl_Position = uProjection * uView * worldPos;
    vFragPos = worldPos;  // Pass world position to fragment shader for linear depth calculation
    vTexCoord = aTexCoords;  // Pass texture coordinates for alpha testing
}
