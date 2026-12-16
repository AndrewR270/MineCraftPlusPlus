#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include "../GameState.h"
#include "../graphics/Texture.h"
#include "UIRenderer.h"
#include <functional>
#include <vector>

// Master controller that owns 2D screen layout, hit-testing, and HUD/menu/inventory rendering
// so main.cpp stays focused on windowing, input callbacks, and 3D world rendering.
class UIManager
{
public:
    using GamemodeCallback = std::function<void(GameMode)>;

    explicit UIManager(UIRenderer &renderer);

    // Registers a callback invoked when the player clicks Survival or Creative on the Start Menu
    void SetOnSelectGamemode(GamemodeCallback callback);

    // Resets transient UI interaction state (such as pending slot swaps) when GameState changes
    void OnGameStateChanged(GameState newState);

    // Records a left-click in screen coordinates for processing during the next Render pass
    void HandleLeftClick(double clickX, double clickY);

    // Renders the active UI screen (START_MENU, PLAYING, or INVENTORY)
    void Render(int screenWidth, int screenHeight,
                double mouseX, double mouseY,
                GameState state, GameMode mode,
                PlayerInventory &inventory,
                const Texture &terrainAtlas,
                float currentTime = 0.0f);

private:
    UIRenderer &m_renderer;
    GamemodeCallback m_onSelectGamemode;

    int m_selectedSwapSlot = -1;
    bool m_leftClickPending = false;
    double m_clickX = 0.0;
    double m_clickY = 0.0;

    static float ComputeUIScale(int screenWidth, int screenHeight);
    static const std::vector<BlockID> &GetCreativeCatalog();

    void DrawHotbar(float uiScale,
                    float slotSize, float slotPad,
                    float hotbarX, float hotbarY, float hotbarWidth, float hotbarBarH,
                    GameMode mode, PlayerInventory &inventory,
                    const Texture &terrainAtlas, bool allowSlotClick);

    void DrawHealthBar(float uiScale,
                       float hotbarX, float hotbarY, float hotbarWidth,
                       const PlayerInventory &inventory,
                       float currentTime);

    void DrawStartMenu(int screenWidth, int screenHeight, float uiScale, double mouseX, double mouseY);

    void DrawPlayingHUD(int screenWidth, int screenHeight, float uiScale,
                        float hotbarX, float hotbarY, float hotbarWidth, float hotbarBarH,
                        float slotSize, float slotPad,
                        GameMode mode, PlayerInventory &inventory,
                        const Texture &terrainAtlas,
                        float currentTime);

    void DrawInventoryScreen(int screenWidth, int screenHeight, float uiScale,
                             double mouseX, double mouseY,
                             float slotSize, float slotPad,
                             float hotbarX, float hotbarY, float hotbarWidth, float hotbarBarH,
                             GameMode mode, PlayerInventory &inventory,
                             const Texture &terrainAtlas);
};

#endif