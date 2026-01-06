#version 330 core

in vec2 aPosition;
in vec2 aTexCoords;

out vec2 vTexCoord;

uniform vec2 uScreenSize;

void main()
{
    // Convert screen-space coordinates (0,0 = bottom-left) to NDC (-1 to 1)
    vec2 ndcPos = (aPosition / uScreenSize) * 2.0 - 1.0;
    // Y axis is already correct (screen-space bottom-left = NDC bottom)
    
    gl_Position = vec4(ndcPos, 0.0, 1.0);
    vTexCoord = aTexCoords;
}
