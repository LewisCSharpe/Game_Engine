#version 330 core

uniform sampler2D uTexture;

in vec2 vTexCoord;
out vec4 FragColor;

void main()               
{  
    vec4 tex = texture(uTexture, vTexCoord); 
    FragColor = tex;
}