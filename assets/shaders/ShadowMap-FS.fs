#version 330 core

// Depth-only fragment shader for shadow mapping
// For point lights (cube maps), we write linear depth (distance from light)
// Supports alpha-based shadow casting - transparent areas don't cast shadows

in vec4 vFragPos;  // Fragment position in world space
in vec2 vTexCoord;  // Texture coordinates

uniform vec3 uLightPos;  // Light position
uniform float uFarPlane;  // Far plane distance
uniform sampler2D uTexture;  // Texture for alpha testing
uniform bool uHasTexture;  // Whether texture is available
uniform bool uTextureTilingEnabled;  // Whether texture tiling is enabled
uniform vec2 uTextureTilingScale;  // Texture tiling scale
uniform float uAlphaThreshold;  // Alpha threshold below which fragments are discarded (default 0.5)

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
        
        // Discard fragment if alpha is below threshold (transparent = no shadow)
        if (texColor.a < uAlphaThreshold)
        {
            discard;
        }
    }
    
    // Calculate linear depth (distance from light)
    float lightDistance = length(vFragPos.xyz - uLightPos);
    
    // Normalize to [0, 1] range using far plane
    lightDistance = lightDistance / uFarPlane;
    
    // Write linear depth to depth buffer
    gl_FragDepth = lightDistance;
}
