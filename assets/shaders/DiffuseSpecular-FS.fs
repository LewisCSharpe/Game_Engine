#version 330 core

struct Light 
{
    vec3 position;
    vec3 diffuse;
    vec3 specular;
    float intensity;
    float range; 
};

uniform sampler2D uTexture;    
uniform mat4 uView;            
uniform Light uLights[32]; // maximum of 32 lights
uniform int uLightCount;
uniform vec2 uTextureTilingScale;
uniform bool uTextureTilingEnabled;
uniform samplerCube uShadowMaps[8];  
uniform int uShadowLightCount; 
uniform bool uShadowEnabled; 
uniform vec3 uShadowLightPositions[8]; 
uniform float uShadowFarPlanes[8];  
                          
in vec2 vTexCoord;  
in vec3 vNormal;  
in vec3 vFragPos;  

out vec4 FragColor;

// Calculate shadow factor using cube shadow map for a specific point light
float CalculateShadowForLight(int lightIndex)
{
    if (lightIndex >= uShadowLightCount || !uShadowEnabled)
    {
        return 1.0;  // No shadow if shadow mapping is disabled or light index invalid
    }
    
    // Calculate direction from light to fragment
    vec3 fragToLight = vFragPos - uShadowLightPositions[lightIndex];
    
    // Sample the cube shadow map using the direction vector
    float closestDepth = texture(uShadowMaps[lightIndex], fragToLight).r;
    
    // Get current depth (distance from light)
    float currentDepth = length(fragToLight);
    
    // Normalize depth to [0, 1] range using far plane
    float farPlane = uShadowFarPlanes[lightIndex];
    currentDepth = currentDepth / farPlane;
    
    // Add bias to prevent shadow acne
    float bias = 0.005;
    
    // Check if current fragment is in shadow
    float shadow = currentDepth - bias > closestDepth ? 0.0 : 1.0;
    
    return shadow;
}

// Calculate combined shadow factor
float CalculateShadow(int lightIndex)
{
    if (lightIndex < uShadowLightCount)
    {
        return CalculateShadowForLight(lightIndex);
    }
    return 1.0;  // Light doesn't cast shadows
}

void main()               
{                         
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