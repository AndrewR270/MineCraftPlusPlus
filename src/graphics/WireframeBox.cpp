#include "WireframeBox.h"
#include <glad/glad.h>
#include <gtc/matrix_transform.hpp>

WireframeBox::WireframeBox()
    : m_shader("shaders/line.vs", "shaders/line.fs")
{
    // Unit cube [-0.5, 0.5]^3 defined as 12 line segments (24 vertices)
    const float h = 0.5f;
    const float lineVertices[] = {
        // Bottom square (y = -h)
        -h, -h, -h, h, -h, -h,
        h, -h, -h, h, -h, h,
        h, -h, h, -h, -h, h,
        -h, -h, h, -h, -h, -h,

        // Top square (y = +h)
        -h, h, -h, h, h, -h,
        h, h, -h, h, h, h,
        h, h, h, -h, h, h,
        -h, h, h, -h, h, -h,

        // Vertical pillars connecting bottom to top
        -h, -h, -h, -h, h, -h,
        h, -h, -h, h, h, -h,
        h, -h, h, h, h, h,
        -h, -h, h, -h, h, h};

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(lineVertices), lineVertices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

WireframeBox::~WireframeBox()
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

void WireframeBox::Draw(const glm::ivec3 &blockPos,
                        const glm::mat4 &view,
                        const glm::mat4 &projection,
                        const glm::vec4 &color,
                        float lineWidth)
{
    // Slight 1.004x expansion avoids z-fighting against block faces
    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(blockPos));
    model = glm::scale(model, glm::vec3(1.004f));

    GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(lineWidth);

    m_shader.use();
    m_shader.setMat4("model", model);
    m_shader.setMat4("view", view);
    m_shader.setMat4("projection", projection);
    glUniform4f(glGetUniformLocation(m_shader.ID, "uColor"), color.r, color.g, color.b, color.a);

    glBindVertexArray(m_vao);
    glDrawArrays(GL_LINES, 0, 24);
    glBindVertexArray(0);

    if (!blendWasEnabled)
    {
        glDisable(GL_BLEND);
    }
}