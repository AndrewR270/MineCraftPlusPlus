#version 330 core
out vec4 FragColor;

in vec2 TexCoord;
in vec3 Tint;
in float Alpha;

uniform sampler2D uAtlas;

void main() {
    vec4 texColor = texture(uAtlas, TexCoord);
    if (texColor.a < 0.25) { discard; }
    FragColor = vec4(texColor.rgb * Tint, texColor.a * Alpha);
}