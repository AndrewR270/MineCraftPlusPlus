#include "UIManager.h"
#include "../world/BlockRegistry.h"
#include <algorithm>
#include <cmath>
#include <string>

UIManager::UIManager(UIRenderer &renderer)
    : m_renderer(renderer)
{
}

void UIManager::SetOnSelectGamemode(GamemodeCallback callback)
{
    m_onSelectGamemode = std::move(callback);
}

void UIManager::OnGameStateChanged(GameState /*newState*/)
{
    m_selectedSwapSlot = -1;
    m_leftClickPending = false;
}

void UIManager::HandleLeftClick(double clickX, double clickY)
{
    m_leftClickPending = true;
    m_clickX = clickX;
    m_clickY = clickY;
}

float UIManager::ComputeUIScale(int screenWidth, int screenHeight)
{
    // Base reference resolution is 1280x720 (uiScale = 1.0f); scales smoothly for smaller windows and 1440p/4K fullscreen
    float scaleX = static_cast<float>(screenWidth) / 1280.0f;
    float scaleY = static_cast<float>(screenHeight) / 720.0f;
    return std::clamp(std::min(scaleX, scaleY), 0.60f, 3.0f);
}

const std::vector<BlockID> &UIManager::GetCreativeCatalog()
{
    static const std::vector<BlockID> catalog = {
        BlockID::GRASS, BlockID::DIRT, BlockID::STONE, BlockID::SAND,
        BlockID::SANDSTONE, BlockID::GRAVEL, BlockID::OAK_LOG, BlockID::SPRUCE_LOG,
        BlockID::OAK_LEAVES, BlockID::SPRUCE_LEAVES, BlockID::SNOW, BlockID::SNOWY_GRASS,
        BlockID::ICE, BlockID::CACTUS, BlockID::COAL_ORE, BlockID::IRON_ORE,
        BlockID::GOLD_ORE, BlockID::LAPIS_ORE, BlockID::REDSTONE_ORE, BlockID::DIAMOND_ORE,
        BlockID::BEDROCK, BlockID::WATER, BlockID::LAVA};
    return catalog;
}

void UIManager::Render(int screenWidth, int screenHeight,
                       double mouseX, double mouseY,
                       GameState state, GameMode mode,
                       PlayerInventory &inventory,
                       const Texture &terrainAtlas,
                       float currentTime)
{
    m_renderer.Begin(screenWidth, screenHeight);

    const float uiScale = ComputeUIScale(screenWidth, screenHeight);
    const float slotSize = 48.0f * uiScale;
    const float slotPad = 6.0f * uiScale;
    // Match Hotbar.png's exact 182x22 aspect ratio (1px border + 9 * 20px slots + 1px border)
    const float hotbarUnit = slotSize / 20.0f;
    const float hotbarWidth = 182.0f * hotbarUnit;
    const float hotbarBarH = 22.0f * hotbarUnit;
    const float hotbarX = (screenWidth - hotbarWidth) * 0.5f;
    const float hotbarY = screenHeight - hotbarBarH - (16.0f * uiScale);

    if (state == GameState::START_MENU)
    {
        DrawStartMenu(screenWidth, screenHeight, uiScale, mouseX, mouseY);
    }
    else if (state == GameState::PLAYING)
    {
        DrawPlayingHUD(screenWidth, screenHeight, uiScale,
                       hotbarX, hotbarY, hotbarWidth, hotbarBarH,
                       slotSize, slotPad,
                       mode, inventory, terrainAtlas, currentTime);
    }
    else if (state == GameState::INVENTORY)
    {
        DrawInventoryScreen(screenWidth, screenHeight, uiScale,
                            mouseX, mouseY,
                            slotSize, slotPad,
                            hotbarX, hotbarY, hotbarWidth, hotbarBarH,
                            mode, inventory, terrainAtlas);
    }

    m_leftClickPending = false;
    m_renderer.End();
}

void UIManager::DrawHealthBar(float uiScale,
                              float hotbarX, float hotbarY, float /*hotbarWidth*/,
                              const PlayerInventory &inventory,
                              float currentTime)
{
    const int numHearts = 10;
    const float heartSize = 18.0f * uiScale;
    const float heartSpacing = 1.0f * uiScale;

    // Align the 10-heart bar with the left edge of the hotbar, sitting just above it
    const float startX = hotbarX;
    const float startY = hotbarY - heartSize - (6.0f * uiScale);

    // Blink briefly right after taking damage (e.g., within 0.6 seconds)
    bool isBlinking = (currentTime - inventory.lastDamageTime) >= 0.0f &&
                      (currentTime - inventory.lastDamageTime) < 0.6f &&
                      (static_cast<int>(std::floor(currentTime * 10.0f)) % 2 == 0);

    unsigned int containerTex = isBlinking ? m_renderer.GetHeartContainerBlinkingTexture()
                                           : m_renderer.GetHeartContainerTexture();
    unsigned int fullTex = isBlinking ? m_renderer.GetHeartFullBlinkingTexture()
                                      : m_renderer.GetHeartFullTexture();
    unsigned int halfTex = isBlinking ? m_renderer.GetHeartHalfBlinkingTexture()
                                      : m_renderer.GetHeartHalfTexture();

    int clampedHealth = std::clamp(inventory.health, 0, inventory.maxHealth);

    for (int i = 0; i < numHearts; i++)
    {
        float hx = startX + i * (heartSize + heartSpacing);
        int heartHpThreshold = (i + 1) * 2;

        if (containerTex != 0)
        {
            m_renderer.DrawTextureCropped(hx, startY, heartSize, heartSize,
                                          containerTex, 0.0f, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
        }
        else
        {
            m_renderer.DrawRectOutline(hx, startY, heartSize, heartSize, 1.5f * uiScale, glm::vec4(0.15f, 0.15f, 0.15f, 0.9f));
        }

        if (clampedHealth >= heartHpThreshold)
        {
            if (fullTex != 0)
            {
                m_renderer.DrawTextureCropped(hx, startY, heartSize, heartSize,
                                              fullTex, 0.0f, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
            }
            else
            {
                m_renderer.DrawRect(hx + 2.0f * uiScale, startY + 2.0f * uiScale,
                                    heartSize - 4.0f * uiScale, heartSize - 4.0f * uiScale,
                                    glm::vec4(0.85f, 0.12f, 0.12f, 1.0f));
            }
        }
        else if (clampedHealth == heartHpThreshold - 1)
        {
            if (halfTex != 0)
            {
                m_renderer.DrawTextureCropped(hx, startY, heartSize, heartSize,
                                              halfTex, 0.0f, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
            }
            else
            {
                m_renderer.DrawRect(hx + 2.0f * uiScale, startY + 2.0f * uiScale,
                                    (heartSize - 4.0f * uiScale) * 0.5f, heartSize - 4.0f * uiScale,
                                    glm::vec4(0.85f, 0.12f, 0.12f, 1.0f));
            }
        }
    }
}

void UIManager::DrawHotbar(float uiScale,
                           float slotSize, float /*slotPad*/,
                           float hotbarX, float hotbarY, float hotbarWidth, float hotbarBarH,
                           GameMode mode, PlayerInventory &inventory,
                           const Texture &terrainAtlas, bool allowSlotClick)
{
    if (m_renderer.GetHotbarTexture() != 0)
    {
        m_renderer.DrawTextureCropped(hotbarX, hotbarY, hotbarWidth, hotbarBarH,
                                      m_renderer.GetHotbarTexture(), 0.0f, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
    }
    else
    {
        m_renderer.DrawRect(hotbarX, hotbarY, hotbarWidth, hotbarBarH, glm::vec4(0.10f, 0.10f, 0.12f, 0.85f));
    }

    // Exact 182x22 hotbar metrics: 1px outer border, nine 20x20 slots, 16x16 inner item icons, 24x24 selection frame
    const float unit = hotbarWidth / 182.0f;
    const float countTextScale = 2.0f * uiScale;

    for (int i = 0; i < 9; i++)
    {
        float sx = hotbarX + (1.0f + i * 20.0f) * unit;
        float sy = hotbarY + 1.0f * unit;
        float sw = 20.0f * unit;
        float sh = 20.0f * unit;

        bool isSelected = (i == inventory.selectedHotbarIndex);
        bool isSwapSource = (m_selectedSwapSlot == i);

        if (isSwapSource)
        {
            m_renderer.DrawRect(sx + 2.0f * unit, sy + 2.0f * unit, 16.0f * unit, 16.0f * unit, glm::vec4(0.35f, 0.55f, 0.85f, 0.55f));
        }

        const ItemStack &stack = inventory.slots[i];
        if (!stack.IsEmpty())
        {
            float iconSize = 16.0f * unit;
            m_renderer.DrawBlockIcon(sx + 2.0f * unit, sy + 2.0f * unit, iconSize, stack.id, terrainAtlas);
            if (mode == GameMode::SURVIVAL && stack.count > 1)
            {
                std::string countStr = std::to_string(stack.count);
                m_renderer.DrawText(countStr,
                                    sx + sw - m_renderer.MeasureTextWidth(countStr, countTextScale) - (1.5f * unit),
                                    sy + sh - (6.5f * unit),
                                    countTextScale, glm::vec4(1.0f));
            }
        }

        if (isSelected)
        {
            if (m_renderer.GetHotbarSelectionTexture() != 0)
            {
                // Classic Hotbar_selection.png is 24x24 centered over the 20x20 slot (-2px outset on each side)
                m_renderer.DrawTextureCropped(sx - 2.0f * unit, sy - 2.0f * unit, 24.0f * unit, 24.0f * unit,
                                              m_renderer.GetHotbarSelectionTexture(), 0.0f, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
            }
            else
            {
                m_renderer.DrawRectOutline(sx, sy, sw, sh, 2.0f * unit, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
            }
        }

        if (allowSlotClick && m_leftClickPending && UIRenderer::IsPointInRect(m_clickX, m_clickY, sx, sy, sw, sh))
        {
            if (mode == GameMode::CREATIVE)
            {
                inventory.selectedHotbarIndex = i;
            }
            else
            {
                if (m_selectedSwapSlot == -1)
                {
                    m_selectedSwapSlot = i;
                }
                else
                {
                    std::swap(inventory.slots[m_selectedSwapSlot], inventory.slots[i]);
                    m_selectedSwapSlot = -1;
                }
            }
            m_leftClickPending = false;
        }
    }
}

void UIManager::DrawStartMenu(int screenWidth, int screenHeight, float uiScale, double mouseX, double mouseY)
{
    m_renderer.DrawTiledTexture(0.0f, 0.0f, static_cast<float>(screenWidth), static_cast<float>(screenHeight),
                                64.0f * uiScale, m_renderer.GetMenuBackgroundTexture(), glm::vec4(0.65f, 0.65f, 0.65f, 1.0f));

    if (m_renderer.GetLogoTexture() != 0 && m_renderer.GetLogoWidth() > 0 && m_renderer.GetLogoHeight() > 0)
    {
        float maxLogoW = std::min(680.0f * uiScale, screenWidth * 0.72f);
        float aspect = static_cast<float>(m_renderer.GetLogoHeight()) / static_cast<float>(m_renderer.GetLogoWidth());
        float logoW = maxLogoW;
        float logoH = logoW * aspect;
        float logoX = (screenWidth - logoW) * 0.5f;
        float logoY = screenHeight * 0.16f;
        m_renderer.DrawTextureCropped(logoX, logoY, logoW, logoH, m_renderer.GetLogoTexture(), 0.0f, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
    }
    else
    {
        std::string title = "MINECRAFT++";
        float titleScale = 6.0f * uiScale;
        float titleW = m_renderer.MeasureTextWidth(title, titleScale);
        float shadowOff = 4.0f * uiScale;
        m_renderer.DrawText(title, (screenWidth - titleW) * 0.5f + shadowOff, screenHeight * 0.22f + shadowOff, titleScale, glm::vec4(0.0f, 0.0f, 0.0f, 0.85f));
        m_renderer.DrawText(title, (screenWidth - titleW) * 0.5f, screenHeight * 0.22f, titleScale, glm::vec4(0.95f, 0.95f, 0.95f, 1.0f));
    }

    float subScale = 2.5f * uiScale;
    std::string sub = "SELECT GAMEMODE";
    float subW = m_renderer.MeasureTextWidth(sub, subScale);
    m_renderer.DrawText(sub, (screenWidth - subW) * 0.5f, screenHeight * 0.36f, subScale, glm::vec4(0.75f, 0.80f, 0.90f, 1.0f));

    float btnW = 360.0f * uiScale;
    float btnH = 40.0f * uiScale;
    float btnX = (screenWidth - btnW) * 0.5f;
    float survY = screenHeight * 0.45f;
    float creaY = survY + btnH + (20.0f * uiScale);
    float btnTextScale = 2.5f * uiScale;

    bool hoverSurv = UIRenderer::IsPointInRect(mouseX, mouseY, btnX, survY, btnW, btnH);
    bool hoverCrea = UIRenderer::IsPointInRect(mouseX, mouseY, btnX, creaY, btnW, btnH);

    m_renderer.DrawButton("Survival", btnX, survY, btnW, btnH, hoverSurv, btnTextScale);
    m_renderer.DrawButton("Creative", btnX, creaY, btnW, btnH, hoverCrea, btnTextScale);

    if (m_leftClickPending)
    {
        bool clickedSurv = hoverSurv || UIRenderer::IsPointInRect(m_clickX, m_clickY, btnX, survY, btnW, btnH);
        bool clickedCrea = hoverCrea || UIRenderer::IsPointInRect(m_clickX, m_clickY, btnX, creaY, btnW, btnH);

        if (clickedSurv && m_onSelectGamemode)
        {
            m_onSelectGamemode(GameMode::SURVIVAL);
        }
        else if (clickedCrea && m_onSelectGamemode)
        {
            m_onSelectGamemode(GameMode::CREATIVE);
        }
        m_leftClickPending = false;
    }
}

void UIManager::DrawPlayingHUD(int screenWidth, int screenHeight, float uiScale,
                               float hotbarX, float hotbarY, float hotbarWidth, float hotbarBarH,
                               float slotSize, float slotPad,
                               GameMode mode, PlayerInventory &inventory,
                               const Texture &terrainAtlas,
                               float currentTime)
{
    float cx = screenWidth * 0.5f;
    float cy = screenHeight * 0.5f;
    float crossHalf = 10.0f * uiScale;
    float crossThick = std::max(2.0f, 3.0f * uiScale);
    m_renderer.DrawRect(cx - crossHalf, cy - crossThick * 0.5f, crossHalf * 2.0f, crossThick, glm::vec4(1.0f, 1.0f, 1.0f, 0.85f));
    m_renderer.DrawRect(cx - crossThick * 0.5f, cy - crossHalf, crossThick, crossHalf * 2.0f, glm::vec4(1.0f, 1.0f, 1.0f, 0.85f));

    // Only draw the health bar in Survival mode
    float nameOffsetY = 26.0f * uiScale;
    if (mode == GameMode::SURVIVAL)
    {
        DrawHealthBar(uiScale, hotbarX, hotbarY, hotbarWidth, inventory, currentTime);
        nameOffsetY += (18.0f * uiScale) + (8.0f * uiScale);
    }

    BlockID activeId = inventory.GetActiveBlockID();
    if (activeId != BlockID::AIR)
    {
        const char *blockName = BlockRegistry::GetInstance().GetBlock(activeId).name;
        std::string nameStr(blockName);
        float nameScale = 2.2f * uiScale;
        float nw = m_renderer.MeasureTextWidth(nameStr, nameScale);
        m_renderer.DrawText(nameStr, (screenWidth - nw) * 0.5f, hotbarY - nameOffsetY, nameScale, glm::vec4(1.0f, 1.0f, 0.85f, 0.95f));
    }

    DrawHotbar(uiScale, slotSize, slotPad,
               hotbarX, hotbarY, hotbarWidth, hotbarBarH,
               mode, inventory, terrainAtlas, false);
}

void UIManager::DrawInventoryScreen(int screenWidth, int screenHeight, float uiScale,
                                    double mouseX, double mouseY,
                                    float slotSize, float slotPad,
                                    float hotbarX, float hotbarY, float hotbarWidth, float hotbarBarH,
                                    GameMode mode, PlayerInventory &inventory,
                                    const Texture &terrainAtlas)
{
    m_renderer.DrawRect(0.0f, 0.0f, static_cast<float>(screenWidth), static_cast<float>(screenHeight),
                        glm::vec4(0.0f, 0.0f, 0.0f, 0.50f));

    // In Survival mode, reserve vertical clearance for the 10-heart bar sitting above the hotbar
    const float healthClearance = (mode == GameMode::SURVIVAL)
                                      ? ((18.0f * uiScale) + (12.0f * uiScale))
                                      : 0.0f;
    const float anchorY = hotbarY - healthClearance;

    const int cols = 9;
    const int rows = 3;

    if (m_renderer.GetInventoryTexture() != 0)
    {
        // Classic Inventory GUI is 176x166 on a 256x256 texture; scale proportionally to available screen height
        const float guiW = 176.0f;
        const float guiH = 166.0f;
        float maxAvailH = std::max(140.0f, anchorY - (24.0f * uiScale));
        float panelScale = std::min(3.0f * uiScale, maxAvailH / guiH);
        float panelW = guiW * panelScale;
        float panelH = guiH * panelScale;
        float panelX = (screenWidth - panelW) * 0.5f;
        float panelY = anchorY - panelH - (14.0f * uiScale);

        float uMax = guiW / 256.0f;
        float vMin = 1.0f - (guiH / 256.0f);
        m_renderer.DrawTextureCropped(panelX, panelY, panelW, panelH, m_renderer.GetInventoryTexture(), 0.0f, vMin, uMax, 1.0f, glm::vec4(1.0f));

        std::string header = "Crafting";
        m_renderer.DrawText(header,
                            panelX + (95.0f / guiW) * panelW,
                            panelY + (6.0f / guiH) * panelH,
                            0.95f * panelScale, glm::vec4(0.25f, 0.25f, 0.25f, 1.0f));

        const float cellSizeTex = 18.0f;
        const float iconSizeTex = 16.0f;
        const float gridStartXTex = 7.0f;
        const float gridStartYTex = 83.0f;

        float cellW = (cellSizeTex / guiW) * panelW;
        float cellH = (cellSizeTex / guiH) * panelH;
        float iconSize = (iconSizeTex / guiW) * panelW;
        float iconOffsetX = ((cellSizeTex - iconSizeTex) * 0.5f / guiW) * panelW;
        float iconOffsetY = ((cellSizeTex - iconSizeTex) * 0.5f / guiH) * panelH;
        float countScale = 0.65f * panelScale;

        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                int idx = r * cols + c;
                float sx = panelX + ((gridStartXTex + c * cellSizeTex) / guiW) * panelW;
                float sy = panelY + ((gridStartYTex + r * cellSizeTex) / guiH) * panelH;

                bool hover = UIRenderer::IsPointInRect(mouseX, mouseY, sx, sy, cellW, cellH);
                int invIndex = 9 + idx;
                bool isSwapSource = (m_selectedSwapSlot == invIndex);

                if (isSwapSource)
                {
                    m_renderer.DrawRect(sx, sy, cellW, cellH, glm::vec4(0.35f, 0.55f, 0.85f, 0.55f));
                }
                else if (hover)
                {
                    m_renderer.DrawRect(sx, sy, cellW, cellH, glm::vec4(1.0f, 1.0f, 1.0f, 0.25f));
                }

                const ItemStack &stack = inventory.slots[invIndex];
                if (!stack.IsEmpty())
                {
                    m_renderer.DrawBlockIcon(sx + iconOffsetX, sy + iconOffsetY, iconSize, stack.id, terrainAtlas);
                    if (mode == GameMode::SURVIVAL && stack.count > 1)
                    {
                        std::string countStr = std::to_string(stack.count);
                        m_renderer.DrawText(countStr,
                                            sx + cellW - m_renderer.MeasureTextWidth(countStr, countScale) - (1.5f * panelScale),
                                            sy + cellH - (6.0f * panelScale),
                                            countScale, glm::vec4(1.0f));
                    }
                }

                if (hover && m_leftClickPending)
                {
                    if (m_selectedSwapSlot == -1)
                    {
                        m_selectedSwapSlot = invIndex;
                    }
                    else
                    {
                        std::swap(inventory.slots[m_selectedSwapSlot], inventory.slots[invIndex]);
                        m_selectedSwapSlot = -1;
                    }
                    m_leftClickPending = false;
                }
            }
        }
    }
    else
    {
        float panelW = cols * slotSize + (cols + 1) * slotPad + (24.0f * uiScale);
        float panelH = rows * slotSize + (rows + 1) * slotPad + (64.0f * uiScale);
        float panelX = (screenWidth - panelW) * 0.5f;
        float panelY = anchorY - panelH - (18.0f * uiScale);

        m_renderer.DrawRect(panelX, panelY, panelW, panelH, glm::vec4(0.14f, 0.15f, 0.18f, 0.95f));
        m_renderer.DrawRectOutline(panelX, panelY, panelW, panelH, 3.0f * uiScale, glm::vec4(0.45f, 0.48f, 0.55f, 1.0f));

        float headerScale = 2.2f * uiScale;
        std::string header = (mode == GameMode::CREATIVE) ? "CREATIVE INVENTORY" : "SURVIVAL INVENTORY";
        m_renderer.DrawText(header, panelX + (16.0f * uiScale), panelY + (16.0f * uiScale), headerScale, glm::vec4(0.95f, 0.95f, 1.0f, 1.0f));

        float gridStartX = panelX + (12.0f * uiScale) + slotPad;
        float gridStartY = panelY + (48.0f * uiScale);
        float iconInset = 8.0f * uiScale;

        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                int idx = r * cols + c;
                float sx = gridStartX + c * (slotSize + slotPad);
                float sy = gridStartY + r * (slotSize + slotPad);
                int invIndex = 9 + idx;

                bool hover = UIRenderer::IsPointInRect(mouseX, mouseY, sx, sy, slotSize, slotSize);
                bool isSwapSource = (m_selectedSwapSlot == invIndex);
                glm::vec4 bg = isSwapSource ? glm::vec4(0.35f, 0.55f, 0.85f, 0.95f)
                                            : (hover ? glm::vec4(0.32f, 0.36f, 0.44f, 0.95f) : glm::vec4(0.22f, 0.22f, 0.26f, 0.9f));
                m_renderer.DrawRect(sx, sy, slotSize, slotSize, bg);

                const ItemStack &stack = inventory.slots[invIndex];
                if (!stack.IsEmpty())
                {
                    m_renderer.DrawBlockIcon(sx + iconInset, sy + iconInset, slotSize - 2.0f * iconInset, stack.id, terrainAtlas);
                    if (mode == GameMode::SURVIVAL && stack.count > 1)
                    {
                        float countScale = 2.0f * uiScale;
                        std::string countStr = std::to_string(stack.count);
                        m_renderer.DrawText(countStr,
                                            sx + slotSize - m_renderer.MeasureTextWidth(countStr, countScale) - (4.0f * uiScale),
                                            sy + slotSize - (16.0f * uiScale),
                                            countScale, glm::vec4(1.0f));
                    }
                }

                if (hover && m_leftClickPending)
                {
                    if (m_selectedSwapSlot == -1)
                    {
                        m_selectedSwapSlot = invIndex;
                    }
                    else
                    {
                        std::swap(inventory.slots[m_selectedSwapSlot], inventory.slots[invIndex]);
                        m_selectedSwapSlot = -1;
                    }
                    m_leftClickPending = false;
                }
            }
        }
    }

    // Keep the health bar visible above the hotbar while viewing the inventory in Survival mode
    if (mode == GameMode::SURVIVAL)
    {
        DrawHealthBar(uiScale, hotbarX, hotbarY, hotbarWidth, inventory, 0.0f);
    }

    DrawHotbar(uiScale, slotSize, slotPad,
               hotbarX, hotbarY, hotbarWidth, hotbarBarH,
               mode, inventory, terrainAtlas, true);
}