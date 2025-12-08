#version 330 core

struct Light 
{
    vec3 position;
    vec3 diffuse;
    vec3 specular;
    float intensity;
};

uniform sampler2D uTexture;    
uniform mat4 uView;            
uniform Light uLights[16]; // maximum of 16 lights
uniform int uLightCount;
                          
in vec2 vTexCoord;  
in vec3 vNormal;  
in vec3 vFragPos;  

layout(location = 0) out vec4 FragColor;// Main color output
layout(location = 1) out vec4 BloomColor;// Bloom output

void main()               
{                         
    vec4 tex = texture(uTexture, vTexCoord); 
    vec3 N = normalize(vNormal);
    vec4 viewPos = inverse(uView) * vec4(0, 0, 0, 1);
    vec3 viewDir = normalize(vec3(viewPos) - vFragPos);
    vec3 totalLighting = vec3(0.0);
    
    // for each light calculate lighting
    for(int i = 0; i < uLightCount; i++) 
    {
        // Diffuse
        vec3 lightDir = normalize(uLights[i].position - vFragPos);
        float diff = max(dot(N, lightDir), 0.0);
        vec3 diffuse = uLights[i].diffuse * diff * uLights[i].intensity;
        
        // Specular
        vec3 reflectDir = reflect(-lightDir, N);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 64);
        vec3 specular = uLights[i].specular * spec * uLights[i].intensity;

        totalLighting += diffuse + specular;
    }
    
    FragColor = vec4(totalLighting, 1.0) * tex;
    
    // Calculate bloom
    float brightness = dot(FragColor.rgb, vec3(0.2126, 0.7152, 0.0722));
    float bloomThreshold = 0.6;
    BloomColor = (brightness > bloomThreshold) ? vec4(FragColor.rgb, 1.0) : vec4(0.0);
}