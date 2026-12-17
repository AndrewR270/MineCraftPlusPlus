#ifndef WIREFRAME_BOX_H
#define WIREFRAME_BOX_H

#include <glm.hpp>
#include "Shader.h"

// Renders a crisp 3D wireframe bounding box around a targeted block position
// using a dedicated line shader and RAII VAO/VBO resources.
class WireframeBox
{
public:
    WireframeBox();
    ~WireframeBox();

    // Non-copyable to avoid double-deleting OpenGL buffer handles
    WireframeBox(const WireframeBox &) = delete;
    WireframeBox &operator=(const WireframeBox &) = delete;

    // Draws a 12-edge outline box slightly expanded around integer block coordinates (bx, by, bz)
    void Draw(const glm::ivec3 &blockPos,
              const glm::mat4 &view,
              const glm::mat4 &projection,
              const glm::vec4 &color = glm::vec4(0.05f, 0.05f, 0.05f, 0.85f),
              float lineWidth = 2.0f);

private:
    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    Shader m_shader;
};

#endif