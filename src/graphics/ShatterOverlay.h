#ifndef SHATTER_OVERLAY_H
#define SHATTER_OVERLAY_H

#include <glm.hpp>
#include "Shader.h"
#include "Texture.h"

// Renders the 10-stage block-breaking crack overlay (row 15, cols 0..9 in textures.png)
// slightly expanded around the targeted block.
class ShatterOverlay
{
public:
    ShatterOverlay();
    ~ShatterOverlay();

    ShatterOverlay(const ShatterOverlay &) = delete;
    ShatterOverlay &operator=(const ShatterOverlay &) = delete;

    // stage is clamped to [0..9], corresponding to row 15, column `stage` in a 16x16 atlas.
    void Draw(const glm::ivec3 &blockPos,
              int stage,
              const glm::mat4 &view,
              const glm::mat4 &projection,
              const Texture &atlas,
              float opacity = 0.85f);

private:
    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    Shader m_shader;
};

#endif