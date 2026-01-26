#version 330 core

in vec4 vFragPos;  
in vec2 vTexCoord;  

uniform vec3 uLightPos;  
uniform float uFarPlane; 
uniform sampler2D uTexture; 
uniform bool uHasTexture; 
uniform bool uTextureTilingEnabled;  
uniform vec2 uTextureTilingScale; 
uniform float uAlphaThreshold; 

void main()
{
    // Sample texture if available to check alpha
    if (uHasTexture)
    {
        // Apply texture tiling if enabled
        vec2 texCoord = vTexCoord;
        if (uTextureTilingEnabled)
        {
            texCoord = vTexCoord * uTextureTilingScale;
        }
        
        vec4 texColor = texture(uTexture, texCoord);
        
        // discard fragment if alpha is below threshold (transparent = no shadow)
        if (texColor.a < uAlphaThreshold)
        {
            discard;
        }
    }
    
    // Calculate distance from light
    float lightDistance = length(vFragPos.xyz - uLightPos);
    
    // normalize to [0, 1] range using far plane
    lightDistance = lightDistance / uFarPlane;
    
    // Write linear depth to depth buffer
    gl_FragDepth = lightDistance;
}
