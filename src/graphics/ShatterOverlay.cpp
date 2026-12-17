#include "ShatterOverlay.h"
#include <glad/glad.h>
#include <gtc/matrix_transform.hpp>
#include <algorithm>

ShatterOverlay::ShatterOverlay()
    : m_shader("shaders/shatter.vs", "shaders/shatter.fs")
{
    // 6 faces * 6 vertices per face * 5 floats per vertex (x, y, z, u, v) = 180 floats.
    // UVs are updated per draw call in Draw() via glBufferSubData for the active crack tile.
    const float h = 0.5f;
    const float cubeVerts[] = {
        // +X face
        h, h, h, 1.0f, 1.0f,
        h, -h, h, 1.0f, 0.0f,
        h, -h, -h, 0.0f, 0.0f,
        h, -h, -h, 0.0f, 0.0f,
        h, h, -h, 0.0f, 1.0f,
        h, h, h, 1.0f, 1.0f,

        // -X face
        -h, h, -h, 1.0f, 1.0f,
        -h, -h, -h, 1.0f, 0.0f,
        -h, -h, h, 0.0f, 0.0f,
        -h, -h, h, 0.0f, 0.0f,
        -h, h, h, 0.0f, 1.0f,
        -h, h, -h, 1.0f, 1.0f,

        // +Y face
        h, h, h, 1.0f, 1.0f,
        h, h, -h, 1.0f, 0.0f,
        -h, h, -h, 0.0f, 0.0f,
        -h, h, -h, 0.0f, 0.0f,
        -h, h, h, 0.0f, 1.0f,
        h, h, h, 1.0f, 1.0f,

        // -Y face
        h, -h, h, 1.0f, 1.0f,
        h, -h, -h, 1.0f, 0.0f,
        -h, -h, -h, 0.0f, 0.0f,
        -h, -h, -h, 0.0f, 0.0f,
        -h, -h, h, 0.0f, 1.0f,
        h, -h, h, 1.0f, 1.0f,

        // +Z face
        -h, h, h, 0.0f, 1.0f,
        -h, -h, h, 0.0f, 0.0f,
        h, -h, h, 1.0f, 0.0f,
        h, -h, h, 1.0f, 0.0f,
        h, h, h, 1.0f, 1.0f,
        -h, h, h, 0.0f, 1.0f,

        // -Z face
        h, h, -h, 1.0f, 1.0f,
        h, -h, -h, 1.0f, 0.0f,
        -h, -h, -h, 0.0f, 0.0f,
        -h, -h, -h, 0.0f, 0.0f,
        -h, h, -h, 0.0f, 1.0f,
        h, h, -h, 1.0f, 1.0f};

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVerts), cubeVerts, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)(3 * sizeof(float)));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

ShatterOverlay::~ShatterOverlay()
{
    if (m_vbo)
    {
        glDeleteBuffers(1, &m_vbo);
        m_vbo = 0;
    }
    if (m_vao)
    {
        glDeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
}

void ShatterOverlay::Draw(const glm::ivec3 &blockPos,
                          int stage,
                          const glm::mat4 &view,
                          const glm::mat4 &projection,
                          const Texture &atlas,
                          float opacity)
{
    const int clampedStage = std::clamp(stage, 0, 9);
    const int col = clampedStage;
    const int row = 15; // Shatter stages sit on row 15, cols 0..9 in textures.png

    const float tileSize = 1.0f / 16.0f;
    const float uMin = col * tileSize;
    const float uMax = (col + 1) * tileSize;
    // OpenGL texture coordinates have v=0 at bottom and v=1 at top
    const float vMax = 1.0f - (row * tileSize);
    const float vMin = 1.0f - ((row + 1) * tileSize);

    const float h = 0.5f;
    float updatedVerts[] = {
        // +X face
        h, h, h, uMax, vMax,
        h, -h, h, uMax, vMin,
        h, -h, -h, uMin, vMin,
        h, -h, -h, uMin, vMin,
        h, h, -h, uMin, vMax,
        h, h, h, uMax, vMax,

        // -X face
        -h, h, -h, uMax, vMax,
        -h, -h, -h, uMax, vMin,
        -h, -h, h, uMin, vMin,
        -h, -h, h, uMin, vMin,
        -h, h, h, uMin, vMax,
        -h, h, -h, uMax, vMax,

        // +Y face
        h, h, h, uMax, vMax,
        h, h, -h, uMax, vMin,
        -h, h, -h, uMin, vMin,
        -h, h, -h, uMin, vMin,
        -h, h, h, uMin, vMax,
        h, h, h, uMax, vMax,

        // -Y face
        h, -h, h, uMax, vMax,
        h, -h, -h, uMax, vMin,
        -h, -h, -h, uMin, vMin,
        -h, -h, -h, uMin, vMin,
        -h, -h, h, uMin, vMax,
        h, -h, h, uMax, vMax,

        // +Z face
        -h, h, h, uMin, vMax,
        -h, -h, h, uMin, vMin,
        h, -h, h, uMax, vMin,
        h, -h, h, uMax, vMin,
        h, h, h, uMax, vMax,
        -h, h, h, uMin, vMax,

        // -Z face
        h, h, -h, uMax, vMax,
        h, -h, -h, uMax, vMin,
        -h, -h, -h, uMin, vMin,
        -h, -h, -h, uMin, vMin,
        -h, h, -h, uMin, vMax,
        h, h, -h, uMax, vMax};

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(updatedVerts), updatedVerts);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // 1.002f scale sits cleanly over block faces (1.0f) and beneath the 1.004f wireframe outline
    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(blockPos));
    model = glm::scale(model, glm::vec3(1.002f));

    GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);

    atlas.Bind(0);
    m_shader.use();
    m_shader.setMat4("model", model);
    m_shader.setMat4("view", view);
    m_shader.setMat4("projection", projection);
    m_shader.setInt("uAtlas", 0);
    glUniform1f(glGetUniformLocation(m_shader.ID, "uOpacity"), opacity);

    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    if (cullWasEnabled)
    {
        glEnable(GL_CULL_FACE);
    }
    if (!blendWasEnabled)
    {
        glDisable(GL_BLEND);
    }
}