#version 330 core

struct Light 
{
    vec3 position;
    vec3 diffuse;
    vec3 specular;
    float intensity;
    float range;  // Light range/falloff distance
};

uniform sampler2D uTexture;    
uniform mat4 uView;            
uniform Light uLights[32]; // maximum of 32 lights
uniform int uLightCount;
uniform vec2 uTextureTilingScale;
uniform bool uTextureTilingEnabled;
uniform sampler2D uShadowMaps[8];  // Shadow map depth textures (up to 8)
uniform int uShadowLightCount;  // Number of shadow-casting lights
uniform bool uShadowEnabled;  // Whether shadow mapping is enabled
                          
in vec2 vTexCoord;  
in vec3 vNormal;  
in vec3 vFragPos;
in vec4 vFragPosLightSpace[8];  // Fragment positions in light space for each shadow light  

out vec4 FragColor;// Main color output

// Calculate shadow factor using shadow map for a specific light
float CalculateShadowForLight(int lightIndex, vec4 fragPosLightSpace)
{
    if (lightIndex >= uShadowLightCount || !uShadowEnabled)
    {
        return 1.0;  // No shadow if shadow mapping is disabled or light index invalid
    }
    
    // Perform perspective divide
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    
    // Transform to [0,1] range
    projCoords = projCoords * 0.5 + 0.5;
    
    // Check if fragment is outside shadow map bounds
    if (projCoords.x < 0.0 || projCoords.x > 1.0 || 
        projCoords.y < 0.0 || projCoords.y > 1.0 ||
        projCoords.z > 1.0)
    {
        return 1.0;  // Outside shadow map = not in shadow
    }
    
    // Get closest depth value from light's perspective
    float closestDepth = texture(uShadowMaps[lightIndex], projCoords.xy).r;
    
    // Get depth of current fragment from light's perspective
    float currentDepth = projCoords.z;
    
    // Add bias to prevent shadow acne
    float bias = 0.005;
    
    // Check if current fragment is in shadow (hard edge shadows)
    float shadow = currentDepth - bias > closestDepth ? 0.0 : 1.0;
    
    return shadow;
}

// Calculate combined shadow factor for a specific light (checks if light casts shadows)
float CalculateShadow(int lightIndex)
{
    if (lightIndex < uShadowLightCount)
    {
        return CalculateShadowForLight(lightIndex, vFragPosLightSpace[lightIndex]);
    }
    return 1.0;  // Light doesn't cast shadows
}

void main()               
{                         
    // Apply texture tiling if enabled
    vec2 texCoord = vTexCoord;
    if (uTextureTilingEnabled)
    {
        texCoord = vTexCoord * uTextureTilingScale;
    }
    vec4 tex = texture(uTexture, texCoord); 
    vec3 N = normalize(vNormal);
    vec4 viewPos = inverse(uView) * vec4(0, 0, 0, 1);
    vec3 viewDir = normalize(vec3(viewPos) - vFragPos);
    vec3 totalLighting = vec3(0.0);
    
    // for each light calculate lighting
    for(int i = 0; i < uLightCount; i++) 
    {
        // Calculate distance from light
        vec3 lightVector = uLights[i].position - vFragPos;
        float distance = length(lightVector);
        
        // Calculate attenuation based on range
        // Smooth falloff: attenuation = max(0.0, 1.0 - (distance/range)^2)^2
        // This provides smooth falloff from full intensity at distance 0 to 0 at range
        float range = uLights[i].range;
        float distanceRatio = distance / range;
        float attenuation = pow(max(0.0, 1.0 - distanceRatio * distanceRatio), 2.0);
        
        // Diffuse
        vec3 lightDir = normalize(lightVector);
        float diff = max(dot(N, lightDir), 0.0);
        vec3 diffuse = uLights[i].diffuse * diff * uLights[i].intensity * attenuation;
        
        // Specular
        vec3 reflectDir = reflect(-lightDir, N);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 64);
        vec3 specular = uLights[i].specular * spec * uLights[i].intensity * attenuation;

        // Calculate shadow factor for this light (if it casts shadows)
        float shadow = CalculateShadow(i);
        
        // Apply shadow to lighting
        totalLighting += (diffuse + specular) * shadow;
    }
    
    FragColor = vec4(totalLighting, 1.0) * tex;
}