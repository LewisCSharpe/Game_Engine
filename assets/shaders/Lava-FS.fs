#version 330 core

in vec2 vUV;
in float vTime;

layout(location = 0) out vec4 FragColor; // Main color output
layout(location = 1) out vec4 BloomColor;// Bloom output

void main()
{
    vec2 uv = vUV * 2; // scale tiling
    
    // Noise generation
    float noise1 = 0.5 + 0.5 * sin(uv.x * 12.0 + vTime * 0.5) * cos(uv.y * 10.0 + vTime * 0.7);
    float noise2 = 0.5 + 0.5 * sin((uv.x + uv.y) * 12.0 + vTime * 0.3) * cos((uv.y - uv.x) * 15.0 + vTime * 0.4);
    float noise3 = 0.5 + 0.5 * sin(uv.y * 8.0 + vTime * 0.2) * cos(uv.x * 12.0 + vTime * 0.6);
    
    // Combine noise, weight values for red, orange and yellow
    float lavaPattern = ((noise1 * 0.7) + (noise2 * 0.3) + (noise3 * 0.3));
    lavaPattern = pow(lavaPattern, 2.0);
    
    // noise value converted to color
    vec3 lavaColor;
    float heat;

    // yellow
    if (lavaPattern > 0.8) 
    {
        heat = smoothstep(0.8, 1.0, lavaPattern);
        lavaColor = mix(vec3(1.0, 0.6, 0.1), vec3(1.0, 0.9, 0.5), heat);
    } 
    // organge
    else if (lavaPattern > 0.5) 
    {
        heat = smoothstep(0.5, 0.8, lavaPattern);
        lavaColor = mix(vec3(1.0, 0.3, 0.0), vec3(1.0, 0.6, 0.1), heat);
    }
    // red
    else 
    {
        heat = smoothstep(0.3, 0.5, lavaPattern);
        lavaColor = mix(vec3(0.8, 0.1, 0.0), vec3(1.0, 0.3, 0.0), heat);
    }
    
    FragColor = vec4(lavaColor, 1.0);

    // apply bloom
    float brightness = dot(lavaColor, vec3(0.2126, 0.7152, 0.0722));
    //                   brightness threshold |                       | multiply bright color by 1.5
    BloomColor = vec4(lavaColor * smoothstep(0.23, 0.6, brightness), 1.5);
}