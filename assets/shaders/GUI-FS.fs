#version 330 core

in vec2 vTexCoord;
out vec4 FragColor;

uniform vec4 uColor;
uniform sampler2D uTexture;
uniform bool uUseTexture;

void main()
{
    if (uUseTexture)
    {
        vec4 texColor = texture(uTexture, vTexCoord);
        FragColor = vec4(texColor.rgb * uColor.rgb, texColor.a * uColor.a);
    }
    else
    {
        FragColor = uColor;
    }
}
