#include "UIManager.h"
#include "../world/BlockRegistry.h"
#include <algorithm>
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
                       const Texture &terrainAtlas)
{
    m_renderer.Begin(screenWidth, screenHeight);

    const float slotSize = 48.0f;
    const float slotPad = 6.0f;
    const float hotbarWidth = 9.0f * slotSize + 10.0f * slotPad;
    const float hotbarX = (screenWidth - hotbarWidth) * 0.5f;
    const float hotbarY = screenHeight - slotSize - 20.0f;
    const float hotbarBarH = slotSize + 2.0f * slotPad;

    if (state == GameState::START_MENU)
    {
        DrawStartMenu(screenWidth, screenHeight, mouseX, mouseY);
    }
    else if (state == GameState::PLAYING)
    {
        DrawPlayingHUD(screenWidth, screenHeight,
                       hotbarX, hotbarY, hotbarWidth, hotbarBarH,
                       mouseX, slotSize, slotPad,
                       mode, inventory, terrainAtlas);
    }
    else if (state == GameState::INVENTORY)
    {
        DrawInventoryScreen(screenWidth, screenHeight,
                            mouseX, mouseY,
                            slotSize, slotPad,
                            hotbarX, hotbarY, hotbarWidth, hotbarBarH,
                            mode, inventory, terrainAtlas);
    }

    m_leftClickPending = false;
    m_renderer.End();
}

void UIManager::DrawHotbar(int /*screenWidth*/, int /*screenHeight*/,
                           double /*mouseX*/, double /*mouseY*/,
                           float slotSize, float slotPad,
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

    const float innerStartX = hotbarX + slotPad;
    const float innerWidth = hotbarWidth - 2.0f * slotPad;
    const float cellPitch = innerWidth / 9.0f;

    for (int i = 0; i < 9; i++)
    {
        float cellX = innerStartX + i * cellPitch;
        float sx = cellX + (cellPitch - slotSize) * 0.5f;
        float sw = slotSize;
        float sy = hotbarY + slotPad;
        float sh = slotSize;

        bool isSelected = (i == inventory.selectedHotbarIndex);
        bool isSwapSource = (m_selectedSwapSlot == i);

        if (isSwapSource)
        {
            m_renderer.DrawRect(sx, sy, sw, sh, glm::vec4(0.35f, 0.55f, 0.85f, 0.55f));
        }

        const ItemStack &stack = inventory.slots[i];
        if (!stack.IsEmpty())
        {
            float iconSize = std::min(sw, sh) - 12.0f;
            m_renderer.DrawBlockIcon(sx + (sw - iconSize) * 0.5f, sy + (sh - iconSize) * 0.5f, iconSize, stack.id, terrainAtlas);
            if (mode == GameMode::SURVIVAL && stack.count > 1)
            {
                std::string countStr = std::to_string(stack.count);
                m_renderer.DrawText(countStr, sx + sw - m_renderer.MeasureTextWidth(countStr, 2.0f) - 3.0f, sy + sh - 15.0f, 2.0f, glm::vec4(1.0f));
            }
        }

        if (isSelected)
        {
            if (m_renderer.GetHotbarSelectionTexture() != 0)
            {
                m_renderer.DrawTextureCropped(sx - 4.0f, sy - 4.0f, sw + 8.0f, sh + 8.0f,
                                              m_renderer.GetHotbarSelectionTexture(), 0.0f, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
            }
            else
            {
                m_renderer.DrawRectOutline(sx - 2.0f, sy - 2.0f, sw + 4.0f, sh + 4.0f, 3.0f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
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

void UIManager::DrawStartMenu(int screenWidth, int screenHeight, double mouseX, double mouseY)
{
    m_renderer.DrawTiledTexture(0.0f, 0.0f, static_cast<float>(screenWidth), static_cast<float>(screenHeight),
                                64.0f, m_renderer.GetMenuBackgroundTexture(), glm::vec4(0.65f, 0.65f, 0.65f, 1.0f));

    if (m_renderer.GetLogoTexture() != 0 && m_renderer.GetLogoWidth() > 0 && m_renderer.GetLogoHeight() > 0)
    {
        float maxLogoW = std::min(680.0f, screenWidth * 0.72f);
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
        float titleScale = 6.0f;
        float titleW = m_renderer.MeasureTextWidth(title, titleScale);
        m_renderer.DrawText(title, (screenWidth - titleW) * 0.5f + 4.0f, screenHeight * 0.22f + 4.0f, titleScale, glm::vec4(0.0f, 0.0f, 0.0f, 0.85f));
        m_renderer.DrawText(title, (screenWidth - titleW) * 0.5f, screenHeight * 0.22f, titleScale, glm::vec4(0.95f, 0.95f, 0.95f, 1.0f));
    }

    std::string sub = "SELECT GAMEMODE";
    float subW = m_renderer.MeasureTextWidth(sub, 2.5f);
    m_renderer.DrawText(sub, (screenWidth - subW) * 0.5f, screenHeight * 0.36f, 2.5f, glm::vec4(0.75f, 0.80f, 0.90f, 1.0f));

    float btnW = 360.0f;
    float btnH = 40.0f;
    float btnX = (screenWidth - btnW) * 0.5f;
    float survY = screenHeight * 0.45f;
    float creaY = survY + btnH + 20.0f;

    bool hoverSurv = UIRenderer::IsPointInRect(mouseX, mouseY, btnX, survY, btnW, btnH);
    bool hoverCrea = UIRenderer::IsPointInRect(mouseX, mouseY, btnX, creaY, btnW, btnH);

    m_renderer.DrawButton("Survival", btnX, survY, btnW, btnH, hoverSurv, 2.5f);
    m_renderer.DrawButton("Creative", btnX, creaY, btnW, btnH, hoverCrea, 2.5f);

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

void UIManager::DrawPlayingHUD(int screenWidth, int screenHeight,
                               float hotbarX, float hotbarY, float hotbarWidth, float hotbarBarH,
                               double mouseX, float slotSize, float slotPad,
                               GameMode mode, PlayerInventory &inventory,
                               const Texture &terrainAtlas)
{
    float cx = screenWidth * 0.5f;
    float cy = screenHeight * 0.5f;
    m_renderer.DrawRect(cx - 10.0f, cy - 1.5f, 20.0f, 3.0f, glm::vec4(1.0f, 1.0f, 1.0f, 0.85f));
    m_renderer.DrawRect(cx - 1.5f, cy - 10.0f, 3.0f, 20.0f, glm::vec4(1.0f, 1.0f, 1.0f, 0.85f));

    BlockID activeId = inventory.GetActiveBlockID();
    if (activeId != BlockID::AIR)
    {
        const char *blockName = BlockRegistry::GetInstance().GetBlock(activeId).name;
        std::string nameStr(blockName);
        float nw = m_renderer.MeasureTextWidth(nameStr, 2.2f);
        m_renderer.DrawText(nameStr, (screenWidth - nw) * 0.5f, hotbarY - 26.0f, 2.2f, glm::vec4(1.0f, 1.0f, 0.85f, 0.95f));
    }

    DrawHotbar(screenWidth, screenHeight, mouseX, 0.0, slotSize, slotPad,
               hotbarX, hotbarY, hotbarWidth, hotbarBarH,
               mode, inventory, terrainAtlas, false);
}

void UIManager::DrawInventoryScreen(int screenWidth, int screenHeight,
                                    double mouseX, double mouseY,
                                    float slotSize, float slotPad,
                                    float hotbarX, float hotbarY, float hotbarWidth, float hotbarBarH,
                                    GameMode mode, PlayerInventory &inventory,
                                    const Texture &terrainAtlas)
{
    m_renderer.DrawRect(0.0f, 0.0f, static_cast<float>(screenWidth), static_cast<float>(screenHeight),
                        glm::vec4(0.0f, 0.0f, 0.0f, 0.50f));

    const int cols = 9;
    const int rows = 3;

    if (mode == GameMode::SURVIVAL && m_renderer.GetInventoryTexture() != 0)
    {
        const float guiW = 176.0f;
        const float guiH = 166.0f;
        float scale = std::min(3.0f, std::max(2.0f, (hotbarY - 32.0f) / guiH));
        float panelW = guiW * scale;
        float panelH = guiH * scale;
        float panelX = (screenWidth - panelW) * 0.5f;
        float panelY = hotbarY - panelH - 14.0f;

        float uMax = guiW / 256.0f;
        float vMin = 1.0f - (guiH / 256.0f);
        m_renderer.DrawTextureCropped(panelX, panelY, panelW, panelH, m_renderer.GetInventoryTexture(), 0.0f, vMin, uMax, 1.0f, glm::vec4(1.0f));

        std::string header = "Crafting";
        m_renderer.DrawText(header, panelX + (95.0f / guiW) * panelW, panelY + (6.0f / guiH) * panelH, 2.8f, glm::vec4(0.25f, 0.25f, 0.25f, 1.0f));

        const float cellSizeTex = 18.0f;
        const float iconSizeTex = 16.0f;
        const float gridStartXTex = 7.0f;
        const float gridStartYTex = 83.0f;

        float cellW = (cellSizeTex / guiW) * panelW;
        float cellH = (cellSizeTex / guiH) * panelH;
        float iconSize = (iconSizeTex / guiW) * panelW;
        float iconOffsetX = ((cellSizeTex - iconSizeTex) * 0.5f / guiW) * panelW;
        float iconOffsetY = ((cellSizeTex - iconSizeTex) * 0.5f / guiH) * panelH;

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
                    if (stack.count > 1)
                    {
                        std::string countStr = std::to_string(stack.count);
                        m_renderer.DrawText(countStr, sx + cellW - m_renderer.MeasureTextWidth(countStr, 1.8f) - 3.0f, sy + cellH - 14.0f, 1.8f, glm::vec4(1.0f));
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
        float panelW = cols * slotSize + (cols + 1) * slotPad + 24.0f;
        float panelH = rows * slotSize + (rows + 1) * slotPad + 64.0f;
        float panelX = (screenWidth - panelW) * 0.5f;
        float panelY = hotbarY - panelH - 18.0f;

        m_renderer.DrawRect(panelX, panelY, panelW, panelH, glm::vec4(0.14f, 0.15f, 0.18f, 0.95f));
        m_renderer.DrawRectOutline(panelX, panelY, panelW, panelH, 3.0f, glm::vec4(0.45f, 0.48f, 0.55f, 1.0f));

        std::string header = "CREATIVE BLOCKS (CLICK TO EQUIP)";
        m_renderer.DrawText(header, panelX + 16.0f, panelY + 16.0f, 2.2f, glm::vec4(0.95f, 0.95f, 1.0f, 1.0f));

        float gridStartX = panelX + 12.0f + slotPad;
        float gridStartY = panelY + 48.0f;

        const auto &catalog = GetCreativeCatalog();
        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                int idx = r * cols + c;
                float sx = gridStartX + c * (slotSize + slotPad);
                float sy = gridStartY + r * (slotSize + slotPad);

                bool hover = UIRenderer::IsPointInRect(mouseX, mouseY, sx, sy, slotSize, slotSize);
                m_renderer.DrawRect(sx, sy, slotSize, slotSize, hover ? glm::vec4(0.32f, 0.36f, 0.44f, 0.95f) : glm::vec4(0.22f, 0.22f, 0.26f, 0.9f));
                if (idx < static_cast<int>(catalog.size()))
                {
                    BlockID catalogBlock = catalog[idx];
                    m_renderer.DrawBlockIcon(sx + 8.0f, sy + 8.0f, slotSize - 16.0f, catalogBlock, terrainAtlas);

                    if (hover)
                    {
                        std::string tip(BlockRegistry::GetInstance().GetBlock(catalogBlock).name);
                        m_renderer.DrawText(tip, panelX + panelW - m_renderer.MeasureTextWidth(tip, 2.0f) - 16.0f, panelY + 16.0f, 2.0f, glm::vec4(0.7f, 1.0f, 0.7f, 1.0f));
                    }

                    if (hover && m_leftClickPending)
                    {
                        int activeSlot = inventory.selectedHotbarIndex;
                        inventory.slots[activeSlot] = {catalogBlock, 1};
                        m_leftClickPending = false;
                    }
                }
            }
        }
    }

    DrawHotbar(screenWidth, screenHeight, mouseX, 0.0, slotSize, slotPad,
               hotbarX, hotbarY, hotbarWidth, hotbarBarH,
               mode, inventory, terrainAtlas, true);
}