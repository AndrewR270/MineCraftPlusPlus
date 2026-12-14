#version 330 core
out vec4 FragColor;
in float Shading;
in vec2 TexCoord;
in float GrassTint;
uniform sampler2D texture1;
void main() {
vec4 texColor = texture(texture1, TexCoord);
    // Classic Minecraft biome green tint color
    vec3 biomeGreen = vec3(0.48f, 0.77f, 0.31f);
    
    // Fast-Graphics Leaf Mode: Fill any transparent/semi-transparent leaf holes (a < 0.5)
    // with deep interior shadow green and force alpha = 1.0 so trunks never x-ray through
    if (texColor.a < 0.5f) {
        if (GrassTint > 0.5f) {
            FragColor = vec4(vec3(0.06f, 0.14f, 0.04f) * Shading, 1.0f);
            return;
        }
        discard;
    }
    
    // Multiply texture color by biome tint if flagged
    vec3 baseColor = (GrassTint > 0.5f) ? (texColor.rgb * biomeGreen) : texColor.rgb;
    float finalAlpha = (GrassTint > 0.5f) ? 1.0f : texColor.a;
    
    FragColor = vec4(baseColor * Shading, finalAlpha);
}