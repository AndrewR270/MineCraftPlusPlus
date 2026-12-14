#version 330 core
out vec4 FragColor;

in vec2 TexCoord;

uniform sampler2D uiTexture;
uniform vec4 uColor;
uniform bool uUseTexture;

void main() {
    if (uUseTexture) {
        vec4 texColor = texture(uiTexture, TexCoord);
        if (texColor.a < 0.1) {
            discard;
        }
        FragColor = texColor * uColor;
    } else {
        FragColor = uColor;
    }
}