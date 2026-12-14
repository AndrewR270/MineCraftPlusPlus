#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm.hpp>
#include <gtc/matrix_transform.hpp>
#include "graphics/Camera.h"
#include "graphics/Shader.h"
#include "graphics/Texture.h"
#include "graphics/Frustum.h"
#include "world/BlockRegistry.h"
#include "world/Chunk.h"
#include "world/World.h"
#include "GameState.h"
#include "gui/UIRenderer.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>

int g_screenWidth = 1280;
int g_screenHeight = 720;

float lastX = g_screenWidth / 2.0f;
float lastY = g_screenHeight / 2.0f;
bool firstMouse = true;

// Shared UI & Game State context passed via GLFW user pointer
struct AppContext
{
    Camera *camera = nullptr;
    GameState state = GameState::START_MENU;
    GameMode mode = GameMode::CREATIVE;
    PlayerInventory inventory;
    int selectedSwapSlot = -1; // Used in Survival inventory for swapping slots
    bool leftClickPressed = false;
    double clickX = 0.0;
    double clickY = 0.0;
};

void SetGameState(GLFWwindow *window, AppContext &ctx, GameState newState)
{
    ctx.state = newState;
    ctx.selectedSwapSlot = -1;
    if (newState == GameState::PLAYING)
    {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        firstMouse = true;
    }
    else
    {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }
}

// Window resize viewport callback
void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    if (width > 0 && height > 0)
    {
        g_screenWidth = width;
        g_screenHeight = height;
        glViewport(0, 0, width, height);
    }
}

// Mouse movement callback for free-cam looking (only active while PLAYING)
void mouse_callback(GLFWwindow *window, double xposIn, double yposIn)
{
    AppContext *ctx = static_cast<AppContext *>(glfwGetWindowUserPointer(window));
    if (!ctx || ctx->state != GameState::PLAYING)
        return;

    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    if (ctx->camera)
    {
        ctx->camera->ProcessMouseMovement(xoffset, yoffset);
    }
}

// Scroll wheel cycles active hotbar slot (0..8)
void scroll_callback(GLFWwindow *window, double /*xoffset*/, double yoffset)
{
    AppContext *ctx = static_cast<AppContext *>(glfwGetWindowUserPointer(window));
    if (!ctx || ctx->state != GameState::PLAYING)
        return;

    if (yoffset > 0)
    {
        ctx->inventory.selectedHotbarIndex = (ctx->inventory.selectedHotbarIndex + 8) % 9;
    }
    else if (yoffset < 0)
    {
        ctx->inventory.selectedHotbarIndex = (ctx->inventory.selectedHotbarIndex + 1) % 9;
    }
}

// Mouse button callback for UI clicks
void mouse_button_callback(GLFWwindow *window, int button, int action, int /*mods*/)
{
    AppContext *ctx = static_cast<AppContext *>(glfwGetWindowUserPointer(window));
    if (!ctx)
        return;

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        if (ctx->state != GameState::PLAYING)
        {
            ctx->leftClickPressed = true;
            glfwGetCursorPos(window, &ctx->clickX, &ctx->clickY);
        }
    }
}

// Key callback for discrete toggles (E for Inventory, ESC for Pause/Menu, 1-9 for Hotbar)
void key_callback(GLFWwindow *window, int key, int /*scancode*/, int action, int /*mods*/)
{
    AppContext *ctx = static_cast<AppContext *>(glfwGetWindowUserPointer(window));
    if (!ctx || action != GLFW_PRESS)
        return;

    if (key == GLFW_KEY_ESCAPE)
    {
        if (ctx->state == GameState::INVENTORY)
        {
            SetGameState(window, *ctx, GameState::PLAYING);
        }
        else if (ctx->state == GameState::PLAYING)
        {
            SetGameState(window, *ctx, GameState::START_MENU);
        }
        else
        {
            glfwSetWindowShouldClose(window, true);
        }
    }
    else if (key == GLFW_KEY_E)
    {
        if (ctx->state == GameState::PLAYING)
        {
            SetGameState(window, *ctx, GameState::INVENTORY);
        }
        else if (ctx->state == GameState::INVENTORY)
        {
            SetGameState(window, *ctx, GameState::PLAYING);
        }
    }
    else if (ctx->state == GameState::PLAYING && key >= GLFW_KEY_1 && key <= GLFW_KEY_9)
    {
        ctx->inventory.selectedHotbarIndex = key - GLFW_KEY_1;
    }
}

int main()
{
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(g_screenWidth, g_screenHeight, "MineCraftPlusPlus", NULL, NULL);
    if (window == NULL)
    {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    // Disable V-Sync (0) to unlock frame rates
    glfwSwapInterval(0);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    Shader ourShader("shaders/vertex.vs", "shaders/fragment.fs");
    UIRenderer ui("shaders/ui.vs", "shaders/ui.fs");

    unsigned int worldSeed = static_cast<unsigned int>(time(nullptr));
    srand(worldSeed);

    World world(worldSeed);

    Texture terrainAtlas("assets/textures/textures.png");
    ourShader.use();
    ourShader.setInt("texture1", 0);

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;
    Camera camera(glm::vec3(8.0f, 105.0f, 25.0f));

    AppContext appCtx;
    appCtx.camera = &camera;
    appCtx.inventory.InitCreativeDefaults();

    int pChunkX = (camera.Position.x >= 0) ? (static_cast<int>(camera.Position.x) / CHUNK_WIDTH) : ((static_cast<int>(camera.Position.x) - CHUNK_WIDTH + 1) / CHUNK_WIDTH);
    int pChunkZ = (camera.Position.z >= 0) ? (static_cast<int>(camera.Position.z) / CHUNK_DEPTH) : ((static_cast<int>(camera.Position.z) - CHUNK_DEPTH + 1) / CHUNK_DEPTH);

    world.UpdateStreaming(pChunkX, pChunkZ, 4, 12);
    world.ProcessQueues(99999.0, 99999.0);

    Frustum camFrustum;
    float lastTime = static_cast<float>(glfwGetTime());
    int nbFrames = 0;

    glfwSetWindowUserPointer(window, &appCtx);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetKeyCallback(window, key_callback);

    // Start in START_MENU with cursor unlocked
    SetGameState(window, appCtx, GameState::START_MENU);

    // List of placeable blocks shown in the Creative Block Picker
    const std::vector<BlockID> creativeCatalog = {
        BlockID::GRASS, BlockID::DIRT, BlockID::STONE, BlockID::SAND,
        BlockID::SANDSTONE, BlockID::GRAVEL, BlockID::OAK_LOG, BlockID::SPRUCE_LOG,
        BlockID::OAK_LEAVES, BlockID::SPRUCE_LEAVES, BlockID::SNOW, BlockID::SNOWY_GRASS,
        BlockID::ICE, BlockID::CACTUS, BlockID::COAL_ORE, BlockID::IRON_ORE,
        BlockID::GOLD_ORE, BlockID::LAPIS_ORE, BlockID::REDSTONE_ORE, BlockID::DIAMOND_ORE,
        BlockID::BEDROCK, BlockID::WATER, BlockID::LAVA};

    // Main Game Render Loop
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Only allow movement when actively PLAYING
        if (appCtx.state == GameState::PLAYING)
        {
            float velocityMultiplier = (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) ? 10.0f : 2.0f;
            float currentDeltaTime = deltaTime * velocityMultiplier;

            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
                camera.ProcessKeyboard(FORWARD, currentDeltaTime);
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
                camera.ProcessKeyboard(BACKWARD, currentDeltaTime);
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
                camera.ProcessKeyboard(LEFT, currentDeltaTime);
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
                camera.ProcessKeyboard(RIGHT, currentDeltaTime);
            if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
                camera.ProcessKeyboard(UP, currentDeltaTime);
            if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
                camera.ProcessKeyboard(DOWN, currentDeltaTime);
        }

        int currentChunkX = (camera.Position.x >= 0) ? (static_cast<int>(camera.Position.x) / CHUNK_WIDTH) : ((static_cast<int>(camera.Position.x) - CHUNK_WIDTH + 1) / CHUNK_WIDTH);
        int currentChunkZ = (camera.Position.z >= 0) ? (static_cast<int>(camera.Position.z) / CHUNK_DEPTH) : ((static_cast<int>(camera.Position.z) - CHUNK_DEPTH + 1) / CHUNK_DEPTH);

        world.UpdateStreaming(currentChunkX, currentChunkZ, 8, 12);
        world.ProcessQueues(1.5, 1.5);

        nbFrames++;
        if (currentFrame - lastTime >= 1.0f)
        {
            char fpsTitle[256];
            double fps = double(nbFrames) / (currentFrame - lastTime);
            snprintf(fpsTitle, sizeof(fpsTitle), "MineCraftPlusPlus | FPS: %.2f | Chunks: %zu | Quads: %zu",
                     fps, world.GetLoadedChunks().size(), world.GetTotalQuads());
            glfwSetWindowTitle(window, fpsTitle);

            nbFrames = 0;
            lastTime = currentFrame;
        }

        glClearColor(0.6f, 0.7f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // ================= 3D WORLD RENDERING =================
        terrainAtlas.Bind(0);
        ourShader.use();

        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)g_screenWidth / (float)g_screenHeight, 0.1f, 500.0f);
        glm::mat4 view = camera.GetViewMatrix();
        camFrustum.Update(projection * view);

        ourShader.setMat4("projection", projection);
        ourShader.setMat4("view", view);

        std::vector<std::pair<glm::vec3, const Chunk *>> visibleChunks;
        visibleChunks.reserve(world.GetLoadedChunks().size());

        for (const auto &[coord, chunk] : world.GetLoadedChunks())
        {
            glm::vec3 minBounds(coord.first * CHUNK_WIDTH, 0.0f, coord.second * CHUNK_DEPTH);
            glm::vec3 maxBounds((coord.first + 1) * CHUNK_WIDTH, static_cast<float>(CHUNK_HEIGHT), (coord.second + 1) * CHUNK_DEPTH);

            if (camFrustum.IsBoxVisible(minBounds, maxBounds))
            {
                visibleChunks.push_back({minBounds, chunk.get()});
            }
        }

        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        for (const auto &[minBounds, chunk] : visibleChunks)
        {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), minBounds);
            ourShader.setMat4("model", model);
            chunk->DrawOpaque();
        }

        std::sort(visibleChunks.begin(), visibleChunks.end(), [&camera](const auto &a, const auto &b)
                  {
            glm::vec3 centerA = a.first + glm::vec3(CHUNK_WIDTH * 0.5f, 0.0f, CHUNK_DEPTH * 0.5f);
            glm::vec3 centerB = b.first + glm::vec3(CHUNK_WIDTH * 0.5f, 0.0f, CHUNK_DEPTH * 0.5f);
            float distSqA = glm::dot(centerA - camera.Position, centerA - camera.Position);
            float distSqB = glm::dot(centerB - camera.Position, centerB - camera.Position);
            return distSqA > distSqB; });

        glEnable(GL_BLEND);
        glDepthMask(GL_FALSE);
        for (const auto &[minBounds, chunk] : visibleChunks)
        {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), minBounds);
            ourShader.setMat4("model", model);
            chunk->DrawTransparent();
        }
        glDepthMask(GL_TRUE);

        // ================= 2D UI RENDERING =================
        double mouseX = 0.0, mouseY = 0.0;
        glfwGetCursorPos(window, &mouseX, &mouseY);

        ui.Begin(g_screenWidth, g_screenHeight);

        const float slotSize = 48.0f;
        const float slotPad = 6.0f;
        const float hotbarWidth = 9.0f * slotSize + 10.0f * slotPad;
        const float hotbarX = (g_screenWidth - hotbarWidth) * 0.5f;
        const float hotbarY = g_screenHeight - slotSize - 20.0f;
        const float hotbarBarH = slotSize + 2.0f * slotPad;

        // Helper lambda to draw the 9-slot hotbar using Hotbar.png once across the bar and Hotbar_selection.png on the active slot
        auto drawHotbar = [&](bool allowSlotClick)
        {
            if (ui.GetHotbarTexture() != 0)
            {
                ui.DrawTextureCropped(hotbarX, hotbarY, hotbarWidth, hotbarBarH,
                                      ui.GetHotbarTexture(), 0.0f, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
            }
            else
            {
                ui.DrawRect(hotbarX, hotbarY, hotbarWidth, hotbarBarH, glm::vec4(0.10f, 0.10f, 0.12f, 0.85f));
            }

            // Align 9 evenly spaced slots across the inner span of the hotbar bar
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

                bool isSelected = (i == appCtx.inventory.selectedHotbarIndex);
                bool isSwapSource = (appCtx.selectedSwapSlot == i);

                if (isSwapSource)
                {
                    ui.DrawRect(sx, sy, sw, sh, glm::vec4(0.35f, 0.55f, 0.85f, 0.55f));
                }

                const ItemStack &stack = appCtx.inventory.slots[i];
                if (!stack.IsEmpty())
                {
                    float iconSize = std::min(sw, sh) - 12.0f;
                    ui.DrawBlockIcon(sx + (sw - iconSize) * 0.5f, sy + (sh - iconSize) * 0.5f, iconSize, stack.id, terrainAtlas);
                    if (appCtx.mode == GameMode::SURVIVAL && stack.count > 1)
                    {
                        std::string countStr = std::to_string(stack.count);
                        ui.DrawText(countStr, sx + sw - ui.MeasureTextWidth(countStr, 2.0f) - 3.0f, sy + sh - 15.0f, 2.0f, glm::vec4(1.0f));
                    }
                }

                if (isSelected)
                {
                    if (ui.GetHotbarSelectionTexture() != 0)
                    {
                        ui.DrawTextureCropped(sx - 4.0f, sy - 4.0f, sw + 8.0f, sh + 8.0f,
                                              ui.GetHotbarSelectionTexture(), 0.0f, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
                    }
                    else
                    {
                        ui.DrawRectOutline(sx - 2.0f, sy - 2.0f, sw + 4.0f, sh + 4.0f, 3.0f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
                    }
                }

                if (allowSlotClick && appCtx.leftClickPressed && UIRenderer::IsPointInRect(appCtx.clickX, appCtx.clickY, sx, sy, sw, sh))
                {
                    if (appCtx.mode == GameMode::CREATIVE)
                    {
                        appCtx.inventory.selectedHotbarIndex = i;
                    }
                    else
                    {
                        if (appCtx.selectedSwapSlot == -1)
                        {
                            appCtx.selectedSwapSlot = i;
                        }
                        else
                        {
                            std::swap(appCtx.inventory.slots[appCtx.selectedSwapSlot], appCtx.inventory.slots[i]);
                            appCtx.selectedSwapSlot = -1;
                        }
                    }
                    appCtx.leftClickPressed = false;
                }
            }
        };

        if (appCtx.state == GameState::START_MENU)
        {
            // Repeating Menu_Background.png clearly visible on the start/pause menu
            ui.DrawTiledTexture(0.0f, 0.0f, static_cast<float>(g_screenWidth), static_cast<float>(g_screenHeight),
                                64.0f, ui.GetMenuBackgroundTexture(), glm::vec4(0.65f, 0.65f, 0.65f, 1.0f));

            if (ui.GetLogoTexture() != 0 && ui.GetLogoWidth() > 0 && ui.GetLogoHeight() > 0)
            {
                float maxLogoW = std::min(680.0f, g_screenWidth * 0.72f);
                float aspect = static_cast<float>(ui.GetLogoHeight()) / static_cast<float>(ui.GetLogoWidth());
                float logoW = maxLogoW;
                float logoH = logoW * aspect;
                float logoX = (g_screenWidth - logoW) * 0.5f;
                float logoY = g_screenHeight * 0.16f;
                ui.DrawTextureCropped(logoX, logoY, logoW, logoH, ui.GetLogoTexture(), 0.0f, 0.0f, 1.0f, 1.0f, glm::vec4(1.0f));
            }
            else
            {
                std::string title = "MINECRAFT++";
                float titleScale = 6.0f;
                float titleW = ui.MeasureTextWidth(title, titleScale);
                ui.DrawText(title, (g_screenWidth - titleW) * 0.5f + 4.0f, g_screenHeight * 0.22f + 4.0f, titleScale, glm::vec4(0.0f, 0.0f, 0.0f, 0.85f));
                ui.DrawText(title, (g_screenWidth - titleW) * 0.5f, g_screenHeight * 0.22f, titleScale, glm::vec4(0.95f, 0.95f, 0.95f, 1.0f));
            }

            std::string sub = "SELECT GAMEMODE";
            float subW = ui.MeasureTextWidth(sub, 2.5f);
            ui.DrawText(sub, (g_screenWidth - subW) * 0.5f, g_screenHeight * 0.36f, 2.5f, glm::vec4(0.75f, 0.80f, 0.90f, 1.0f));

            float btnW = 360.0f;
            float btnH = 40.0f;
            float btnX = (g_screenWidth - btnW) * 0.5f;
            float survY = g_screenHeight * 0.45f;
            float creaY = survY + btnH + 20.0f;

            bool hoverSurv = UIRenderer::IsPointInRect(mouseX, mouseY, btnX, survY, btnW, btnH);
            bool hoverCrea = UIRenderer::IsPointInRect(mouseX, mouseY, btnX, creaY, btnW, btnH);

            ui.DrawButton("Survival", btnX, survY, btnW, btnH, hoverSurv, 2.5f);
            ui.DrawButton("Creative", btnX, creaY, btnW, btnH, hoverCrea, 2.5f);

            if (appCtx.leftClickPressed)
            {
                bool clickedSurv = hoverSurv || UIRenderer::IsPointInRect(appCtx.clickX, appCtx.clickY, btnX, survY, btnW, btnH);
                bool clickedCrea = hoverCrea || UIRenderer::IsPointInRect(appCtx.clickX, appCtx.clickY, btnX, creaY, btnW, btnH);

                if (clickedSurv)
                {
                    appCtx.mode = GameMode::SURVIVAL;
                    appCtx.inventory.ClearAll();
                    appCtx.inventory.AddBlock(BlockID::DIRT, 16);
                    appCtx.inventory.AddBlock(BlockID::OAK_LOG, 8);
                    SetGameState(window, appCtx, GameState::PLAYING);
                }
                else if (clickedCrea)
                {
                    appCtx.mode = GameMode::CREATIVE;
                    appCtx.inventory.InitCreativeDefaults();
                    SetGameState(window, appCtx, GameState::PLAYING);
                }
                appCtx.leftClickPressed = false;
            }
        }
        else if (appCtx.state == GameState::PLAYING)
        {
            // Center Crosshair
            float cx = g_screenWidth * 0.5f;
            float cy = g_screenHeight * 0.5f;
            ui.DrawRect(cx - 10.0f, cy - 1.5f, 20.0f, 3.0f, glm::vec4(1.0f, 1.0f, 1.0f, 0.85f));
            ui.DrawRect(cx - 1.5f, cy - 10.0f, 3.0f, 20.0f, glm::vec4(1.0f, 1.0f, 1.0f, 0.85f));

            // Active Block HUD

            BlockID activeId = appCtx.inventory.GetActiveBlockID();
            if (activeId != BlockID::AIR)
            {
                const char *blockName = BlockRegistry::GetInstance().GetBlock(activeId).name;
                std::string nameStr(blockName);
                float nw = ui.MeasureTextWidth(nameStr, 2.2f);
                ui.DrawText(nameStr, (g_screenWidth - nw) * 0.5f, hotbarY - 26.0f, 2.2f, glm::vec4(1.0f, 1.0f, 0.85f, 0.95f));
            }

            drawHotbar(false);
        }
        else if (appCtx.state == GameState::INVENTORY)
        {
            // Darken the 3D world behind the inventory panel without drawing a dirt background
            ui.DrawRect(0.0f, 0.0f, static_cast<float>(g_screenWidth), static_cast<float>(g_screenHeight),
                        glm::vec4(0.0f, 0.0f, 0.0f, 0.50f));

            const int cols = 9;
            const int rows = 3;

            if (appCtx.mode == GameMode::SURVIVAL && ui.GetInventoryTexture() != 0)
            {
                // Classic Inventory GUI is 176x166 on a 256x256 texture; scale cleanly to fit above the hotbar
                const float guiW = 176.0f;
                const float guiH = 166.0f;
                float scale = std::min(3.0f, std::max(2.0f, (hotbarY - 32.0f) / guiH));
                float panelW = guiW * scale;
                float panelH = guiH * scale;
                float panelX = (g_screenWidth - panelW) * 0.5f;
                float panelY = hotbarY - panelH - 14.0f;

                float uMax = guiW / 256.0f;
                float vMin = 1.0f - (guiH / 256.0f);
                ui.DrawTextureCropped(panelX, panelY, panelW, panelH, ui.GetInventoryTexture(), 0.0f, vMin, uMax, 1.0f, glm::vec4(1.0f));

                std::string header = "Crafting";
                ui.DrawText(header, panelX + (95.0f / guiW) * panelW, panelY + (6.0f / guiH) * panelH, 2.8f, glm::vec4(0.25f, 0.25f, 0.25f, 1.0f));

                // In 176x166 space, the 3x9 backpack starts at (7, 83) with 18x18 cells (16x16 icon inside)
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
                        bool isSwapSource = (appCtx.selectedSwapSlot == invIndex);

                        if (isSwapSource)
                        {
                            ui.DrawRect(sx, sy, cellW, cellH, glm::vec4(0.35f, 0.55f, 0.85f, 0.55f));
                        }
                        else if (hover)
                        {
                            ui.DrawRect(sx, sy, cellW, cellH, glm::vec4(1.0f, 1.0f, 1.0f, 0.25f));
                        }

                        const ItemStack &stack = appCtx.inventory.slots[invIndex];
                        if (!stack.IsEmpty())
                        {
                            ui.DrawBlockIcon(sx + iconOffsetX, sy + iconOffsetY, iconSize, stack.id, terrainAtlas);
                            if (stack.count > 1)
                            {
                                std::string countStr = std::to_string(stack.count);
                                ui.DrawText(countStr, sx + cellW - ui.MeasureTextWidth(countStr, 1.8f) - 3.0f, sy + cellH - 14.0f, 1.8f, glm::vec4(1.0f));
                            }
                        }

                        if (hover && appCtx.leftClickPressed)
                        {
                            if (appCtx.selectedSwapSlot == -1)
                            {
                                appCtx.selectedSwapSlot = invIndex;
                            }
                            else
                            {
                                std::swap(appCtx.inventory.slots[appCtx.selectedSwapSlot], appCtx.inventory.slots[invIndex]);
                                appCtx.selectedSwapSlot = -1;
                            }
                            appCtx.leftClickPressed = false;
                        }
                    }
                }
            }
            else
            {
                float panelW = cols * slotSize + (cols + 1) * slotPad + 24.0f;
                float panelH = rows * slotSize + (rows + 1) * slotPad + 64.0f;
                float panelX = (g_screenWidth - panelW) * 0.5f;
                float panelY = hotbarY - panelH - 18.0f;

                ui.DrawRect(panelX, panelY, panelW, panelH, glm::vec4(0.14f, 0.15f, 0.18f, 0.95f));
                ui.DrawRectOutline(panelX, panelY, panelW, panelH, 3.0f, glm::vec4(0.45f, 0.48f, 0.55f, 1.0f));

                std::string header = "CREATIVE BLOCKS (CLICK TO EQUIP)";
                ui.DrawText(header, panelX + 16.0f, panelY + 16.0f, 2.2f, glm::vec4(0.95f, 0.95f, 1.0f, 1.0f));

                float gridStartX = panelX + 12.0f + slotPad;
                float gridStartY = panelY + 48.0f;

                for (int r = 0; r < rows; r++)
                {
                    for (int c = 0; c < cols; c++)
                    {
                        int idx = r * cols + c;
                        float sx = gridStartX + c * (slotSize + slotPad);
                        float sy = gridStartY + r * (slotSize + slotPad);

                        bool hover = UIRenderer::IsPointInRect(mouseX, mouseY, sx, sy, slotSize, slotSize);
                        ui.DrawRect(sx, sy, slotSize, slotSize, hover ? glm::vec4(0.32f, 0.36f, 0.44f, 0.95f) : glm::vec4(0.22f, 0.22f, 0.26f, 0.9f));
                        if (idx < static_cast<int>(creativeCatalog.size()))
                        {
                            BlockID catalogBlock = creativeCatalog[idx];
                            ui.DrawBlockIcon(sx + 8.0f, sy + 8.0f, slotSize - 16.0f, catalogBlock, terrainAtlas);

                            if (hover)
                            {
                                std::string tip(BlockRegistry::GetInstance().GetBlock(catalogBlock).name);
                                ui.DrawText(tip, panelX + panelW - ui.MeasureTextWidth(tip, 2.0f) - 16.0f, panelY + 16.0f, 2.0f, glm::vec4(0.7f, 1.0f, 0.7f, 1.0f));
                            }

                            if (hover && appCtx.leftClickPressed)
                            {
                                int activeSlot = appCtx.inventory.selectedHotbarIndex;
                                appCtx.inventory.slots[activeSlot] = {catalogBlock, 1};
                                appCtx.leftClickPressed = false;
                            }
                        }
                    }
                }
            }

            drawHotbar(true);
            appCtx.leftClickPressed = false; // Clear unhandled clicks
        }

        ui.End();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}