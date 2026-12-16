#include "UIRenderer.h"
#include <stb_image.h>
#include <gtc/matrix_transform.hpp>
#include <cctype>
#include <cmath>
#include <iostream>

unsigned int UIRenderer::LoadGUITexture(const char *path, int *outWidth, int *outHeight)
{
    int width = 0, height = 0, nrChannels = 0;
    stbi_set_flip_vertically_on_load(true);
    // Force 4-channel RGBA so row stride is always 4-byte aligned and alpha is preserved
    unsigned char *data = stbi_load(path, &width, &height, &nrChannels, 4);

    if (!data || width <= 0 || height <= 0)
    {
        std::cerr << "WARNING::UI::FAILED_TO_LOAD_TEXTURE: " << path << std::endl;
        if (data)
            stbi_image_free(data);
        return 0;
    }

    if (outWidth)
        *outWidth = width;
    if (outHeight)
        *outHeight = height;

    unsigned int textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    // Crisp nearest-neighbor filtering for pixel-art GUI elements
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    stbi_image_free(data);
    return textureID;
}

UIRenderer::UIRenderer(const char *vsPath, const char *fsPath)
    : m_shader(vsPath, fsPath)
{
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, nullptr, GL_DYNAMIC_DRAW);

    // Layout: vec2 pos (location 0), vec2 texCoord (location 1)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Load official GUI assets from assets/gui/
    m_menuBgTex = LoadGUITexture("assets/gui/Menu_Background.png");
    m_buttonTex = LoadGUITexture("assets/gui/Button.png");
    m_buttonHighlightedTex = LoadGUITexture("assets/gui/Button_highlighted.png");
    m_hotbarTex = LoadGUITexture("assets/gui/Hotbar.png");
    m_hotbarSelectionTex = LoadGUITexture("assets/gui/Hotbar_selection.png");
    m_inventoryTex = LoadGUITexture("assets/gui/Inventory.png");
    m_logoTex = LoadGUITexture("assets/gui/MCPPLogo.png", &m_logoWidth, &m_logoHeight);
    m_heartContainerTex = LoadGUITexture("assets/gui/Container.png");
    m_heartContainerBlinkingTex = LoadGUITexture("assets/gui/Container_blinking.png");
    m_heartFullTex = LoadGUITexture("assets/gui/Full.png");
    m_heartFullBlinkingTex = LoadGUITexture("assets/gui/Full_blinking.png");
    m_heartHalfTex = LoadGUITexture("assets/gui/Half.png");
    m_heartHalfBlinkingTex = LoadGUITexture("assets/gui/Half_blinking.png");
}

UIRenderer::~UIRenderer()
{
    if (m_menuBgTex)
        glDeleteTextures(1, &m_menuBgTex);
    if (m_buttonTex)
        glDeleteTextures(1, &m_buttonTex);
    if (m_buttonHighlightedTex)
        glDeleteTextures(1, &m_buttonHighlightedTex);
    if (m_hotbarTex)
        glDeleteTextures(1, &m_hotbarTex);
    if (m_hotbarSelectionTex)
        glDeleteTextures(1, &m_hotbarSelectionTex);
    if (m_inventoryTex)
        glDeleteTextures(1, &m_inventoryTex);
    if (m_logoTex)
        glDeleteTextures(1, &m_logoTex);
    if (m_heartContainerTex)
        glDeleteTextures(1, &m_heartContainerTex);
    if (m_heartContainerBlinkingTex)
        glDeleteTextures(1, &m_heartContainerBlinkingTex);
    if (m_heartFullTex)
        glDeleteTextures(1, &m_heartFullTex);
    if (m_heartFullBlinkingTex)
        glDeleteTextures(1, &m_heartFullBlinkingTex);
    if (m_heartHalfTex)
        glDeleteTextures(1, &m_heartHalfTex);
    if (m_heartHalfBlinkingTex)
        glDeleteTextures(1, &m_heartHalfBlinkingTex);

    if (m_vbo)
        glDeleteBuffers(1, &m_vbo);
    if (m_vao)
        glDeleteVertexArrays(1, &m_vao);
}

void UIRenderer::Begin(int screenWidth, int screenHeight)
{
    m_screenWidth = (screenWidth > 0) ? screenWidth : 1;
    m_screenHeight = (screenHeight > 0) ? screenHeight : 1;

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    m_shader.use();
    glm::mat4 ortho = glm::ortho(0.0f, static_cast<float>(m_screenWidth),
                                 static_cast<float>(m_screenHeight), 0.0f, -1.0f, 1.0f);
    m_shader.setMat4("projection", ortho);
    m_shader.setInt("uiTexture", 0);

    glBindVertexArray(m_vao);
}

void UIRenderer::End()
{
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
}

void UIRenderer::SubmitQuad(float x, float y, float w, float h, float uMin, float vMin, float uMax, float vMax)
{
    // Note: in top-down screen space (y=0 at top), vMax is top of tile and vMin is bottom of tile
    float vertices[6][4] = {
        {x, y + h, uMin, vMin},
        {x, y, uMin, vMax},
        {x + w, y, uMax, vMax},

        {x, y + h, uMin, vMin},
        {x + w, y, uMax, vMax},
        {x + w, y + h, uMax, vMin}};

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void UIRenderer::SubmitTexturedQuad(const glm::vec2 &p0, const glm::vec2 &p1, const glm::vec2 &p2, const glm::vec2 &p3,
                                    const UVCoord &uv, const glm::vec4 &color)
{
    // p0 = bottom-left, p1 = top-left, p2 = top-right, p3 = bottom-right of the face
    glUniform4f(glGetUniformLocation(m_shader.ID, "uColor"), color.r, color.g, color.b, color.a);

    float vertices[6][4] = {
        {p0.x, p0.y, uv.uMin, uv.vMin},
        {p1.x, p1.y, uv.uMin, uv.vMax},
        {p2.x, p2.y, uv.uMax, uv.vMax},

        {p0.x, p0.y, uv.uMin, uv.vMin},
        {p2.x, p2.y, uv.uMax, uv.vMax},
        {p3.x, p3.y, uv.uMax, uv.vMin}};

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void UIRenderer::DrawRect(float x, float y, float w, float h, const glm::vec4 &color)
{
    glUniform1i(glGetUniformLocation(m_shader.ID, "uUseTexture"), 0);
    glUniform4f(glGetUniformLocation(m_shader.ID, "uColor"), color.r, color.g, color.b, color.a);
    SubmitQuad(x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f);
}

void UIRenderer::DrawTextureID(float x, float y, float w, float h, unsigned int texID, float uMin, float vMin, float uMax, float vMax, const glm::vec4 &tint)
{
    if (texID == 0)
    {
        DrawRect(x, y, w, h, tint);
        return;
    }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texID);
    glUniform1i(glGetUniformLocation(m_shader.ID, "uUseTexture"), 1);
    glUniform4f(glGetUniformLocation(m_shader.ID, "uColor"), tint.r, tint.g, tint.b, tint.a);
    SubmitQuad(x, y, w, h, uMin, vMin, uMax, vMax);
}

void UIRenderer::DrawTextureCropped(float x, float y, float w, float h, unsigned int texID, float uMin, float vMin, float uMax, float vMax, const glm::vec4 &tint)
{
    DrawTextureID(x, y, w, h, texID, uMin, vMin, uMax, vMax, tint);
}

void UIRenderer::DrawRectOutline(float x, float y, float w, float h, float thickness, const glm::vec4 &color)
{
    DrawRect(x, y, w, thickness, color);                                                // Top
    DrawRect(x, y + h - thickness, w, thickness, color);                                // Bottom
    DrawRect(x, y + thickness, thickness, h - 2.0f * thickness, color);                 // Left
    DrawRect(x + w - thickness, y + thickness, thickness, h - 2.0f * thickness, color); // Right
}

void UIRenderer::DrawTexturedRect(float x, float y, float w, float h, const UVCoord &uv, const Texture &atlas, const glm::vec4 &tint)
{
    atlas.Bind(0);
    glUniform1i(glGetUniformLocation(m_shader.ID, "uUseTexture"), 1);
    glUniform4f(glGetUniformLocation(m_shader.ID, "uColor"), tint.r, tint.g, tint.b, tint.a);
    SubmitQuad(x, y, w, h, uv.uMin, uv.vMin, uv.uMax, uv.vMax);
}

void UIRenderer::DrawTiledTexture(float x, float y, float w, float h, float tileSize, unsigned int texID, const glm::vec4 &tint)
{
    if (texID == 0 || tileSize <= 0.0f)
    {
        DrawRect(x, y, w, h, tint);
        return;
    }

    for (float py = y; py < y + h; py += tileSize)
    {
        float drawH = std::min(tileSize, (y + h) - py);
        float vSpan = drawH / tileSize;
        for (float px = x; px < x + w; px += tileSize)
        {
            float drawW = std::min(tileSize, (x + w) - px);
            float uSpan = drawW / tileSize;
            DrawTextureID(px, py, drawW, drawH, texID, 0.0f, 1.0f - vSpan, uSpan, 1.0f, tint);
        }
    }
}

void UIRenderer::DrawButton(const std::string &label, float x, float y, float w, float h, bool hovered, float textScale)
{
    unsigned int tex = hovered ? m_buttonHighlightedTex : m_buttonTex;
    if (tex == 0)
        tex = m_buttonTex;

    if (tex != 0)
    {
        // 3-slice horizontal draw (keeps 3px left/right pixel bevels crisp on a 200x20 Minecraft button)
        const float capU = 3.0f / 200.0f;
        const float capW = (h / 20.0f) * 3.0f; // Scale 3px cap proportionally to button height

        if (w > capW * 2.0f)
        {
            DrawTextureID(x, y, capW, h, tex, 0.0f, 0.0f, capU, 1.0f, glm::vec4(1.0f));
            DrawTextureID(x + capW, y, w - 2.0f * capW, h, tex, capU, 0.0f, 1.0f - capU, 1.0f, glm::vec4(1.0f));
            DrawTextureID(x + w - capW, y, capW, h, tex, 1.0f - capU, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
        }
        else
        {
            DrawTextureID(x, y, w, h, tex, 0.0f, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
        }
    }
    else
    {
        DrawRect(x, y, w, h, hovered ? glm::vec4(0.35f, 0.45f, 0.65f, 0.95f) : glm::vec4(0.25f, 0.25f, 0.28f, 0.95f));
        DrawRectOutline(x, y, w, h, 2.0f, hovered ? glm::vec4(1.0f) : glm::vec4(0.6f));
    }

    float textW = MeasureTextWidth(label, textScale);
    float textH = 7.0f * textScale;
    float tx = x + (w - textW) * 0.5f;
    float ty = y + (h - textH) * 0.5f;

    glm::vec4 textColor = hovered ? glm::vec4(1.0f, 1.0f, 0.63f, 1.0f) : glm::vec4(0.88f, 0.88f, 0.88f, 1.0f);
    DrawText(label, tx + 2.0f, ty + 2.0f, textScale, glm::vec4(0.22f, 0.22f, 0.22f, 0.95f));
    DrawText(label, tx, ty, textScale, textColor);
}

void UIRenderer::DrawBlockIcon(float x, float y, float size, BlockID id, const Texture &atlas)
{
    if (id == BlockID::AIR)
        return;

    const BlockData &data = BlockRegistry::GetInstance().GetBlock(id);
    atlas.Bind(0);
    glUniform1i(glGetUniformLocation(m_shader.ID, "uUseTexture"), 1);

    // Classic isometric projection vertices inside the [x, x+size] x [y, y+size] slot box
    // Matches Java Minecraft's GUI item block orientation (top face + front-left + front-right)
    float insetX = (id == BlockID::CACTUS) ? (size * 0.06f) : 0.0f;
    float waterDrop = (id == BlockID::WATER) ? (size * 0.07f) : 0.0f;

    float cx = x + size * 0.5f;
    float leftX = x + size * 0.06f + insetX;
    float rightX = x + size * 0.94f - insetX;

    float topY = y + size * 0.04f + waterDrop;
    float upperMidY = y + size * 0.27f + waterDrop;
    float centerY = y + size * 0.50f + waterDrop;
    float lowerMidY = y + size * 0.73f;
    float bottomY = y + size * 0.96f;

    glm::vec2 vTop(cx, topY);
    glm::vec2 vUpperLeft(leftX, upperMidY);
    glm::vec2 vUpperRight(rightX, upperMidY);
    glm::vec2 vCenter(cx, centerY);
    glm::vec2 vLowerLeft(leftX, lowerMidY);
    glm::vec2 vLowerRight(rightX, lowerMidY);
    glm::vec2 vBottom(cx, bottomY);

    bool isLeaf = (id == BlockID::OAK_LEAVES || id == BlockID::SPRUCE_LEAVES);
    glm::vec3 biomeGreen(0.48f, 0.77f, 0.31f);
    float alpha = (id == BlockID::WATER || id == BlockID::ICE) ? 0.88f : 1.0f;

    // 1. Top Face (+Y, brightest: 1.0)
    glm::vec3 topTint = (id == BlockID::GRASS || isLeaf) ? biomeGreen : glm::vec3(1.0f);
    SubmitTexturedQuad(vUpperLeft, vTop, vUpperRight, vCenter, data.top, glm::vec4(topTint * 1.0f, alpha));

    // 2. Front-Left Face (medium shade: 0.80)
    glm::vec3 sideTint = isLeaf ? biomeGreen : glm::vec3(1.0f);
    SubmitTexturedQuad(vLowerLeft, vUpperLeft, vCenter, vBottom, data.side, glm::vec4(sideTint * 0.80f, alpha));

    // 3. Front-Right Face (shadowed shade: 0.60)
    SubmitTexturedQuad(vBottom, vCenter, vUpperRight, vLowerRight, data.side, glm::vec4(sideTint * 0.60f, alpha));
}

bool UIRenderer::IsPointInRect(double px, double py, float x, float y, float w, float h)
{
    return (px >= x && px <= x + w && py >= y && py <= y + h);
}

// Compact 5x7 bitmap glyphs for uppercase, lowercase, digits, and basic punctuation
static const uint8_t *GetGlyph5x7(char c)
{
    static const uint8_t SPACE[7] = {0, 0, 0, 0, 0, 0, 0};

    // Uppercase A-Z
    static const uint8_t A[7] = {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    static const uint8_t B[7] = {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E};
    static const uint8_t C[7] = {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E};
    static const uint8_t D[7] = {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C};
    static const uint8_t E[7] = {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F};
    static const uint8_t F[7] = {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10};
    static const uint8_t G[7] = {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F};
    static const uint8_t H[7] = {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    static const uint8_t I[7] = {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
    static const uint8_t J[7] = {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C};
    static const uint8_t K[7] = {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11};
    static const uint8_t L[7] = {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
    static const uint8_t M[7] = {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
    static const uint8_t N[7] = {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11};
    static const uint8_t O[7] = {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
    static const uint8_t P[7] = {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10};
    static const uint8_t Q[7] = {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D};
    static const uint8_t R[7] = {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11};
    static const uint8_t S[7] = {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E};
    static const uint8_t T[7] = {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
    static const uint8_t U[7] = {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
    static const uint8_t V[7] = {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04};
    static const uint8_t W[7] = {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11};
    static const uint8_t X[7] = {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11};
    static const uint8_t Y[7] = {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04};
    static const uint8_t Z[7] = {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F};

    // Lowercase a-z (aligned to 5x7 baseline with descenders on g, j, p, q, y)
    static const uint8_t a[7] = {0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F};
    static const uint8_t b[7] = {0x10, 0x10, 0x1E, 0x11, 0x11, 0x11, 0x1E};
    static const uint8_t c_lo[7] = {0x00, 0x00, 0x0E, 0x11, 0x10, 0x11, 0x0E};
    static const uint8_t d[7] = {0x01, 0x01, 0x0F, 0x11, 0x11, 0x11, 0x0F};
    static const uint8_t e[7] = {0x00, 0x00, 0x0E, 0x11, 0x1F, 0x10, 0x0E};
    static const uint8_t f[7] = {0x06, 0x09, 0x08, 0x1E, 0x08, 0x08, 0x08};
    static const uint8_t g[7] = {0x00, 0x0F, 0x11, 0x11, 0x0F, 0x01, 0x0E};
    static const uint8_t h[7] = {0x10, 0x10, 0x1E, 0x11, 0x11, 0x11, 0x11};
    static const uint8_t i[7] = {0x04, 0x00, 0x0C, 0x04, 0x04, 0x04, 0x0E};
    static const uint8_t j[7] = {0x02, 0x00, 0x06, 0x02, 0x02, 0x12, 0x0C};
    static const uint8_t k[7] = {0x10, 0x10, 0x12, 0x14, 0x18, 0x14, 0x12};
    static const uint8_t l[7] = {0x0C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
    static const uint8_t m[7] = {0x00, 0x00, 0x1A, 0x15, 0x15, 0x11, 0x11};
    static const uint8_t n[7] = {0x00, 0x00, 0x1E, 0x11, 0x11, 0x11, 0x11};
    static const uint8_t o[7] = {0x00, 0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E};
    static const uint8_t p[7] = {0x00, 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10};
    static const uint8_t q[7] = {0x00, 0x0F, 0x11, 0x11, 0x0F, 0x01, 0x01};
    static const uint8_t r[7] = {0x00, 0x00, 0x16, 0x19, 0x10, 0x10, 0x10};
    static const uint8_t s[7] = {0x00, 0x00, 0x0F, 0x10, 0x0E, 0x01, 0x1E};
    static const uint8_t t[7] = {0x08, 0x08, 0x1E, 0x08, 0x08, 0x09, 0x06};
    static const uint8_t u[7] = {0x00, 0x00, 0x11, 0x11, 0x11, 0x13, 0x0D};
    static const uint8_t v[7] = {0x00, 0x00, 0x11, 0x11, 0x11, 0x0A, 0x04};
    static const uint8_t w[7] = {0x00, 0x00, 0x11, 0x11, 0x15, 0x15, 0x0A};
    static const uint8_t x[7] = {0x00, 0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11};
    static const uint8_t y[7] = {0x00, 0x11, 0x11, 0x11, 0x0F, 0x01, 0x0E};
    static const uint8_t z[7] = {0x00, 0x00, 0x1F, 0x02, 0x04, 0x08, 0x1F};

    // Digits 0-9
    static const uint8_t D0[7] = {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E};
    static const uint8_t D1[7] = {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E};
    static const uint8_t D2[7] = {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F};
    static const uint8_t D3[7] = {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E};
    static const uint8_t D4[7] = {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02};
    static const uint8_t D5[7] = {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E};
    static const uint8_t D6[7] = {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E};
    static const uint8_t D7[7] = {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08};
    static const uint8_t D8[7] = {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E};
    static const uint8_t D9[7] = {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C};

    // Punctuation
    static const uint8_t PLUS[7] = {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00};
    static const uint8_t MINUS[7] = {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00};
    static const uint8_t COLON[7] = {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00};
    static const uint8_t PERIOD[7] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C};
    static const uint8_t COMMA[7] = {0x00, 0x00, 0x00, 0x00, 0x04, 0x04, 0x08};
    static const uint8_t EXCLAM[7] = {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04};
    static const uint8_t QUEST[7] = {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04};
    static const uint8_t SLASH[7] = {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10};
    static const uint8_t LPAR[7] = {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02};
    static const uint8_t RPAR[7] = {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08};

    switch (c)
    {
    case 'A':
        return A;
    case 'B':
        return B;
    case 'C':
        return C;
    case 'D':
        return D;
    case 'E':
        return E;
    case 'F':
        return F;
    case 'G':
        return G;
    case 'H':
        return H;
    case 'I':
        return I;
    case 'J':
        return J;
    case 'K':
        return K;
    case 'L':
        return L;
    case 'M':
        return M;
    case 'N':
        return N;
    case 'O':
        return O;
    case 'P':
        return P;
    case 'Q':
        return Q;
    case 'R':
        return R;
    case 'S':
        return S;
    case 'T':
        return T;
    case 'U':
        return U;
    case 'V':
        return V;
    case 'W':
        return W;
    case 'X':
        return X;
    case 'Y':
        return Y;
    case 'Z':
        return Z;

    case 'a':
        return a;
    case 'b':
        return b;
    case 'c':
        return c_lo;
    case 'd':
        return d;
    case 'e':
        return e;
    case 'f':
        return f;
    case 'g':
        return g;
    case 'h':
        return h;
    case 'i':
        return i;
    case 'j':
        return j;
    case 'k':
        return k;
    case 'l':
        return l;
    case 'm':
        return m;
    case 'n':
        return n;
    case 'o':
        return o;
    case 'p':
        return p;
    case 'q':
        return q;
    case 'r':
        return r;
    case 's':
        return s;
    case 't':
        return t;
    case 'u':
        return u;
    case 'v':
        return v;
    case 'w':
        return w;
    case 'x':
        return x;
    case 'y':
        return y;
    case 'z':
        return z;

    case '0':
        return D0;
    case '1':
        return D1;
    case '2':
        return D2;
    case '3':
        return D3;
    case '4':
        return D4;
    case '5':
        return D5;
    case '6':
        return D6;
    case '7':
        return D7;
    case '8':
        return D8;
    case '9':
        return D9;

    case '+':
        return PLUS;
    case '-':
        return MINUS;
    case ':':
        return COLON;
    case '.':
        return PERIOD;
    case ',':
        return COMMA;
    case '!':
        return EXCLAM;
    case '?':
        return QUEST;
    case '/':
        return SLASH;
    case '(':
        return LPAR;
    case ')':
        return RPAR;
    default:
        return SPACE;
    }
}

float UIRenderer::MeasureTextWidth(const std::string &text, float scale) const
{
    if (text.empty())
        return 0.0f;
    return static_cast<float>(text.size()) * (6.0f * scale) - scale;
}

void UIRenderer::DrawText(const std::string &text, float x, float y, float scale, const glm::vec4 &color)
{
    glUniform1i(glGetUniformLocation(m_shader.ID, "uUseTexture"), 0);
    glUniform4f(glGetUniformLocation(m_shader.ID, "uColor"), color.r, color.g, color.b, color.a);

    float cursorX = x;
    for (char c : text)
    {
        const uint8_t *glyph = GetGlyph5x7(c);
        for (int row = 0; row < 7; row++)
        {
            uint8_t rowBits = glyph[row];
            for (int col = 0; col < 5; col++)
            {
                if (rowBits & (1 << (4 - col)))
                {
                    SubmitQuad(cursorX + col * scale, y + row * scale, scale, scale, 0.0f, 0.0f, 1.0f, 1.0f);
                }
            }
        }
        cursorX += 6.0f * scale;
    }
}