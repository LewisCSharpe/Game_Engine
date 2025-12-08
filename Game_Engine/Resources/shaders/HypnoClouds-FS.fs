#version 330 core

in vec2 vTexCoord; 
in float vTime;    
in float vSideScroll;

layout(location = 0) out vec4 FragColor;// Main color output
layout(location = 1) out vec4 BloomColor;// Bloom output

// Hyperbolic tangent function for single float
float tanh(float x) 
{
    float ex = exp(x);
    float emx = exp(-x);
    return (ex - emx) / (ex + emx);
}

// Hyperbolic tangent function for vec3
vec3 tanh(vec3 v) 
{
    return vec3(tanh(v.x), tanh(v.y), tanh(v.z));
}

void main() 
{
    vec4 finalColor = vec4(0.0);
    
    // Normalize UV tex coords
    vec2 normalizedUV = (vTexCoord * 2.0 - 1.0) * 3.0;
    float time = vTime / 5.0;
    
    // Raymarching parameters
    float rayDepth = 0.5;
    float distance = 0.0;
    float verticalSeparation = 0.0;
    
    // fixed aspect ratio for my background object
    vec2 resolution = vec2(4.5);
    
    // Raymarching loop
    for(int iterations = 0; iterations < 100; iterations++) 
    {
        // sample point in 3d space, incremented on x axis by side scroll
        vec3 samplePoint = rayDepth * normalize(vec3(normalizedUV + normalizedUV, 0.0) - vec3(resolution.xyy)) + vec3(vSideScroll, 0, 0);
        
        // Turbulance creating cloud effect (lower = smoother)
        float turbulanceAmount = 90.0f;
        for(distance = 5; distance < turbulanceAmount; distance += distance) 
        {
            samplePoint += 0.6 * sin(samplePoint.yzx * distance - 0.2 * time) / distance;
        }
        
        // Distance clouds are seprated vertically
        verticalSeparation = 0.32 - abs(samplePoint.y);
        
        // Dynamic step
        float stepSize = 0.005 + max(verticalSeparation, -verticalSeparation * 0.2) / 4.0;
        rayDepth += distance = stepSize;
        
        // Final color detemined based on position and time
        finalColor += (cos(verticalSeparation / 0.07 + samplePoint.x + 0.5 * time - 
                      vec4(5, 3, 2, 0)) + 1.5) * exp(verticalSeparation / 0.1) / distance;


    }

    // Tone mapping reducing bright colors
    finalColor.rgb = tanh(finalColor.rgb * finalColor.rgb / 8e8);
    finalColor.a = 1.0;  // alpha = 1 (opaque)
    
    FragColor = finalColor;

    // Apply bloom
    float brightness = dot(FragColor.rgb, vec3(0.2126, 0.7152, 0.0722));
    BloomColor = vec4(FragColor.rgb * smoothstep(0.5, 0.8, brightness), 1.0);

}