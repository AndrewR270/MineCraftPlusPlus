#version 330 core
layout (location = 0) in vec2 aPos;       // Quad corner in [-0.5, 0.5]
layout (location = 1) in vec2 aLocalUV;   // Quad corner UV in [0, 1]

out vec2 TexCoord;
out vec3 Tint;
out float Alpha;

uniform mat4 view;
uniform mat4 projection;

// Per-particle uniforms
uniform vec3 uWorldPos;
uniform float uSize;
uniform vec4 uUVRect;   // (uMin, vMin, uMax, vMax)
uniform vec3 uTint;
uniform float uAlpha;

void main()
{
    // Billboard the quad toward the camera using the view matrix right/up axes
    vec3 camRight = vec3(view[0][0], view[1][0], view[2][0]);
    vec3 camUp    = vec3(view[0][1], view[1][1], view[2][1]);

    vec3 worldPos = uWorldPos + (camRight * aPos.x * uSize) + (camUp * aPos.y * uSize);
    gl_Position = projection * view * vec4(worldPos, 1.0);

    TexCoord = mix(uUVRect.xy, uUVRect.zw, aLocalUV);
    Tint = uTint;
    Alpha = uAlpha;
}