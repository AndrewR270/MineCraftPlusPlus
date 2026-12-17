#version 330 core
out vec4 FragColor;

in vec2 TexCoord;

uniform sampler2D uAtlas;
uniform float uOpacity;

void main()
{
    vec4 crackSample = texture(uAtlas, TexCoord);
    // Discard transparent/background pixels of the crack tile so the underlying block remains visible
    if (crackSample.a < 0.15) { discard; }
    // Darken crack lines slightly with alpha blending for a classic mining shatter overlay
    float alpha = clamp(crackSample.a * uOpacity, 0.0, 1.0);
    FragColor = vec4(crackSample.rgb * 0.25, alpha);
}