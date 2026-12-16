#ifndef UI_RENDERER_H
#define UI_RENDERER_H

#include <glad/glad.h>
#include <glm.hpp>
#include <string>
#include "../graphics/Shader.h"
#include "../graphics/Texture.h"
#include "../world/Block.h"
#include "../world/BlockRegistry.h"

class UIRenderer
{
public:
    UIRenderer(const char *vsPath, const char *fsPath);
    ~UIRenderer();

    void Begin(int screenWidth, int screenHeight);
    void End();

    // Primitive drawing helpers (screen coordinates: (0,0) = top-left)
    void DrawRect(float x, float y, float w, float h, const glm::vec4 &color);
    void DrawRectOutline(float x, float y, float w, float h, float thickness, const glm::vec4 &color);
    void DrawTexturedRect(float x, float y, float w, float h, const UVCoord &uv, const Texture &atlas, const glm::vec4 &tint = glm::vec4(1.0f));

    // Draws a block icon from the terrain atlas with proper grass/leaf tinting
    void DrawBlockIcon(float x, float y, float size, BlockID id, const Texture &atlas);

    // Draws a repeating/tiled GUI texture across a screen rectangle
    void DrawTiledTexture(float x, float y, float w, float h, float tileSize, unsigned int texID, const glm::vec4 &tint = glm::vec4(1.0f));

    // Draws a GUI texture cropped to explicit UV bounds (0..1)
    void DrawTextureCropped(float x, float y, float w, float h, unsigned int texID, float uMin, float vMin, float uMax, float vMax, const glm::vec4 &tint = glm::vec4(1.0f));

    // Draws a Minecraft-styled button using Button.png / Button_highlighted.png and centered text with shadow
    void DrawButton(const std::string &label, float x, float y, float w, float h, bool hovered, float textScale = 3.0f);

    // Accessors for loaded GUI textures in assets/gui/
    unsigned int GetMenuBackgroundTexture() const { return m_menuBgTex; }
    unsigned int GetHotbarTexture() const { return m_hotbarTex; }
    unsigned int GetHotbarSelectionTexture() const { return m_hotbarSelectionTex; }
    unsigned int GetInventoryTexture() const { return m_inventoryTex; }
    unsigned int GetLogoTexture() const { return m_logoTex; }
    unsigned int GetHeartContainerTexture() const { return m_heartContainerTex; }
    unsigned int GetHeartContainerBlinkingTexture() const { return m_heartContainerBlinkingTex; }
    unsigned int GetHeartFullTexture() const { return m_heartFullTex; }
    unsigned int GetHeartFullBlinkingTexture() const { return m_heartFullBlinkingTex; }
    unsigned int GetHeartHalfTexture() const { return m_heartHalfTex; }
    unsigned int GetHeartHalfBlinkingTexture() const { return m_heartHalfBlinkingTex; }
    int GetLogoWidth() const { return m_logoWidth; }
    int GetLogoHeight() const { return m_logoHeight; }

    // Built-in crisp 5x7 pixel bitmap font renderer
    void DrawText(const std::string &text, float x, float y, float scale, const glm::vec4 &color);
    float MeasureTextWidth(const std::string &text, float scale) const;

    // Helper for UI button hit-testing
    static bool IsPointInRect(double px, double py, float x, float y, float w, float h);

private:
    Shader m_shader;
    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    int m_screenWidth = 1280;
    int m_screenHeight = 720;

    // Loaded GUI texture handles from assets/gui/
    unsigned int m_menuBgTex = 0;
    unsigned int m_buttonTex = 0;
    unsigned int m_buttonHighlightedTex = 0;
    unsigned int m_hotbarTex = 0;
    unsigned int m_hotbarSelectionTex = 0;
    unsigned int m_inventoryTex = 0;
    unsigned int m_logoTex = 0;
    unsigned int m_heartContainerTex = 0;
    unsigned int m_heartContainerBlinkingTex = 0;
    unsigned int m_heartFullTex = 0;
    unsigned int m_heartFullBlinkingTex = 0;
    unsigned int m_heartHalfTex = 0;
    unsigned int m_heartHalfBlinkingTex = 0;
    int m_logoWidth = 0;
    int m_logoHeight = 0;

    static unsigned int LoadGUITexture(const char *path, int *outWidth = nullptr, int *outHeight = nullptr);
    void DrawTextureID(float x, float y, float w, float h, unsigned int texID, float uMin, float vMin, float uMax, float vMax, const glm::vec4 &tint);
    void SubmitQuad(float x, float y, float w, float h, float uMin, float vMin, float uMax, float vMax);
    void SubmitTexturedQuad(const glm::vec2 &p0, const glm::vec2 &p1, const glm::vec2 &p2, const glm::vec2 &p3,
                            const UVCoord &uv, const glm::vec4 &color);
};

#endif