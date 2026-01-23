#version 330 core

in vec2 vTexCoord;
out vec4 FragColor;

uniform sampler2D uScene;
uniform sampler2D uBloomBlur;
uniform float uGamma;

void main()
{
    float exposure = 1.0f;
    vec3 hdrColor = texture(uScene, vTexCoord).rgb;
    
    // Blur the bloom (already done in previous pass, this is the blurred result)
    vec3 bloomColor = texture(uBloomBlur, vTexCoord).rgb;

    // Combine original scene with blurred bloom
    hdrColor += bloomColor;

    // Tone mapping
    vec3 result = vec3(1.0) - exp(-hdrColor * exposure);

    // Correct with gamma      
    result = pow(result, vec3(1.0 / uGamma));
    FragColor = vec4(result, 1.0);
}