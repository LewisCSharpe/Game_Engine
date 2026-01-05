#version 330 core

in vec2 vTexCoord;
in float vTime;

layout(location = 0) out vec4 FragColor; // Main color output
layout(location = 1) out vec4 BloomColor; // Bloom output

void main()
{
    vec2 uv = vTexCoord * 8.0;
    float time = vTime * 0.5;
    
    uv.x += time / 3; // move on x axis

    // Plasma noise pattern
    float v1 = sin(uv.x * 5.0 + time);
    float v2 = sin(uv.y * 3.0 + time * 1.3);
    float v3 = sin((uv.x + uv.y) * 7.0 + time * 0.7);
    float v4 = sin(length(uv) * 10.0 + time * 2.0);
    
    float plasma = (v1 + v2 + v3 + v4) / 4.0;
    
    // Cycle through various colors
    vec3 color1 = vec3(0.5, 0.2, 0.0);
    vec3 color2 = vec3(0.8, 0.5, 0.0);
    vec3 color3 = vec3(0.0, 0.5, 0.8);
    
    vec3 color = mix(color1, color2, smoothstep(-1.0, 1.0, plasma));
    color = mix(color, color3, smoothstep(-0.5, 0.5, plasma * sin(time * 0.3)));
    
    FragColor = vec4(color, 1.0);

    float brightness = dot(color, vec3(0.2126, 0.7152, 0.0722));
    BloomColor = vec4(color * smoothstep(0.05, 0.8, brightness), 1.5);
}