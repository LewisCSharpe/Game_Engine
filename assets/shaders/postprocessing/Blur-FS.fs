#version 330 core

out vec4 FragColor;
  
in vec2 vTexCoord;

uniform sampler2D image;
  
uniform bool horizontal;
uniform float uBlurDistance; // Blur distance (multiplier for tex_offset)
uniform float weight[5] = float[] (0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216); // bloom weighting

// Helper function to clamp texture coordinates to [0,1] to prevent edge bleeding
vec2 clampTexCoord(vec2 coord)
{
    return clamp(coord, vec2(0.0), vec2(1.0));
}

void main()
{             
    vec2 tex_offset = uBlurDistance / textureSize(image, 0); // size of texel
    vec3 result = texture(image, clampTexCoord(vTexCoord)).rgb * weight[0]; // current fragment's contribution
    // horizontal blur
    if(horizontal)
    {
        for(int i = 1; i < 5; ++i)
        {
            result += texture(image, clampTexCoord(vTexCoord + vec2(tex_offset.x * i, 0.0))).rgb * weight[i];
            result += texture(image, clampTexCoord(vTexCoord - vec2(tex_offset.x * i, 0.0))).rgb * weight[i];
        }
    }
    // vertical blur
    else
    {
        for(int i = 1; i < 5; ++i)
        {
            result += texture(image, clampTexCoord(vTexCoord + vec2(0.0, tex_offset.y * i))).rgb * weight[i];
            result += texture(image, clampTexCoord(vTexCoord - vec2(0.0, tex_offset.y * i))).rgb * weight[i];
        }
    }
    FragColor = vec4(result, 1.0);
}