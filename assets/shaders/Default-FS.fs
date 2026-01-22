#version 330 core

uniform sampler2D uTexture;
uniform vec2 uTextureTilingScale;
uniform bool uTextureTilingEnabled;

in vec2 vTexCoord;
out vec4 FragColor;

void main()               
{  
    vec2 texCoord = vTexCoord;
    if (uTextureTilingEnabled)
    {
        texCoord = vTexCoord * uTextureTilingScale;
    }
    vec4 tex = texture(uTexture, texCoord); 
    FragColor = tex;
}