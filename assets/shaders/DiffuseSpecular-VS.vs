#version 330 core

in vec3 aPosition;
in vec2 aTexCoords;
in vec3 aNormal;

uniform mat4 uProjection;
uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uLightSpaceMatrices[8];  // For shadow mapping (up to 8 lights)
uniform int uShadowLightCount;  // Number of shadow-casting lights
                                       
out vec2 vTexCoord;
out vec3 vNormal;
out vec3 vFragPos;
out vec4 vFragPosLightSpace[8];  // Fragment positions in light space for each shadow light
                                       
void main()                             
{                                      
    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
    vTexCoord = aTexCoords;
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vFragPos = vec3(uModel * vec4(aPosition, 1.0));
    
    // Calculate light space positions for all shadow-casting lights
    for (int i = 0; i < 8; ++i)
    {
        if (i < uShadowLightCount)
        {
            vFragPosLightSpace[i] = uLightSpaceMatrices[i] * uModel * vec4(aPosition, 1.0);
        }
        else
        {
            vFragPosLightSpace[i] = vec4(0.0);
        }
    }
}                                     