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
#include "world/BlockBreaker.h"
#include "GameState.h"
#include "gui/UIRenderer.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>
#include "gui/UIManager.h"
#include <stb_image.h>
#include <algorithm>
#include <stb_image.h>
#include "graphics/WireframeBox.h"
#include "graphics/ShatterOverlay.h"
#include "graphics/ParticleSystem.h"

int g_screenWidth = 1280;
int g_screenHeight = 720;

float lastX = g_screenWidth / 2.0f;
float lastY = g_screenHeight / 2.0f;
bool firstMouse = true;

// Shared UI & Game State context passed via GLFW user pointer
struct AppContext
{
    Camera *camera = nullptr;
    World *world = nullptr;
    BlockBreaker *breaker = nullptr;
    ParticleSystem *particles = nullptr;
    GameState state = GameState::START_MENU;
    GameMode mode = GameMode::CREATIVE;
    PlayerInventory inventory;
    UIManager *uiManager = nullptr;
};

namespace
{
    constexpr float kBlockReachDistance = 6.0f;

    // Prevents placing a solid block directly inside the camera/player volume
    bool IntersectsPlayerEye(const glm::ivec3 &blockPos, const glm::vec3 &eyePos)
    {
        glm::vec3 minB = glm::vec3(blockPos) - glm::vec3(0.5f);
        glm::vec3 maxB = glm::vec3(blockPos) + glm::vec3(0.5f);
        return (eyePos.x >= minB.x && eyePos.x <= maxB.x) &&
               (eyePos.y >= minB.y - 1.5f && eyePos.y <= maxB.y + 0.2f) &&
               (eyePos.z >= minB.z && eyePos.z <= maxB.z);
    }
}

void SetGameState(GLFWwindow *window, AppContext &ctx, GameState newState)
{
    ctx.state = newState;
    if (newState != GameState::PLAYING && ctx.breaker)
    {
        ctx.breaker->Reset();
    }
    if (ctx.uiManager)
    {
        ctx.uiManager->OnGameStateChanged(newState);
    }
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

// Scroll wheel cycles active hotbar slot (0..8) while PLAYING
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

// Mouse button callback delegated to UIManager when not in free-cam gameplay
void mouse_button_callback(GLFWwindow *window, int button, int action, int /*mods*/)
{
    AppContext *ctx = static_cast<AppContext *>(glfwGetWindowUserPointer(window));
    if (!ctx)
        return;

    if (ctx->state != GameState::PLAYING)
    {
        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && ctx->uiManager)
        {
            double cx = 0.0, cy = 0.0;
            glfwGetCursorPos(window, &cx, &cy);
            ctx->uiManager->HandleLeftClick(cx, cy);
        }
        return;
    }

    if (action != GLFW_PRESS || !ctx->camera || !ctx->world)
        return;

    RaycastResult hit = ctx->world->Raycast(ctx->camera->Position, ctx->camera->Front, kBlockReachDistance);
    if (!hit.hit)
        return;

    if (button == GLFW_MOUSE_BUTTON_LEFT && ctx->mode == GameMode::CREATIVE)
    {
        // Creative mode continues breaking blocks immediately on left-click
        if (ctx->particles)
        {
            ctx->particles->SpawnBlockBreak(hit.hitPos, hit.blockId);
        }
        ctx->world->SetBlock(hit.hitPos.x, hit.hitPos.y, hit.hitPos.z, BlockID::AIR);
    }
    else if (button == GLFW_MOUSE_BUTTON_RIGHT)
    {
        ItemStack &activeStack = ctx->inventory.slots[ctx->inventory.selectedHotbarIndex];
        if (activeStack.IsEmpty() || activeStack.id == BlockID::AIR)
            return;

        if (hit.placePos.y < 0 || hit.placePos.y >= CHUNK_HEIGHT)
            return;

        if (ctx->world->GetBlock(hit.placePos.x, hit.placePos.y, hit.placePos.z) != BlockID::AIR)
            return;

        const BlockData &placeData = BlockRegistry::GetInstance().GetBlock(activeStack.id);
        if (placeData.isSolid && IntersectsPlayerEye(hit.placePos, ctx->camera->Position))
            return;

        ctx->world->SetBlock(hit.placePos.x, hit.placePos.y, hit.placePos.z, activeStack.id);
        if (ctx->mode == GameMode::SURVIVAL)
        {
            activeStack.count--;
            if (activeStack.count <= 0)
            {
                activeStack.Clear();
            }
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

    // Set runtime window/taskbar icon (GLFW expects unflipped top-to-bottom RGBA pixels)
    stbi_set_flip_vertically_on_load(false);
    int iconW = 0, iconH = 0, iconChannels = 0;
    unsigned char *iconPixels = stbi_load("assets/gui/MCPPLogo.png", &iconW, &iconH, &iconChannels, 4);
    if (iconPixels && iconW > 0 && iconH > 0)
    {
        GLFWimage windowIcon;
        windowIcon.width = iconW;
        windowIcon.height = iconH;
        windowIcon.pixels = iconPixels;
        glfwSetWindowIcon(window, 1, &windowIcon);
    }
    if (iconPixels)
    {
        stbi_image_free(iconPixels);
    }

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
    WireframeBox targetBox;
    ShatterOverlay shatterOverlay;
    BlockBreaker blockBreaker;
    ParticleSystem particleSystem;
    UIRenderer ui("shaders/ui.vs", "shaders/ui.fs");
    UIManager uiManager(ui);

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
    appCtx.world = &world;
    appCtx.breaker = &blockBreaker;
    appCtx.particles = &particleSystem;
    appCtx.inventory.ClearAll();
    appCtx.uiManager = &uiManager;

    uiManager.SetOnSelectGamemode([&](GameMode chosenMode)
                                  {
        appCtx.mode = chosenMode;
        appCtx.inventory.ClearAll();
        if (chosenMode == GameMode::CREATIVE)
        {
            // Keep hotbar slots (0..8) empty; place all block types into main inventory slots (9..35)
            const std::vector<BlockID> allBlocks = {
                BlockID::DIRT, BlockID::GRASS, BlockID::STONE, BlockID::BEDROCK,
                BlockID::COAL_ORE, BlockID::IRON_ORE, BlockID::GOLD_ORE, BlockID::LAPIS_ORE,
                BlockID::DIAMOND_ORE, BlockID::REDSTONE_ORE, BlockID::SAND, BlockID::SANDSTONE,
                BlockID::GRAVEL, BlockID::SNOW, BlockID::SNOWY_GRASS, BlockID::ICE,
                BlockID::OAK_LOG, BlockID::SPRUCE_LOG, BlockID::OAK_LEAVES, BlockID::SPRUCE_LEAVES,
                BlockID::CACTUS, BlockID::WATER, BlockID::LAVA
            };
            for (size_t i = 0; i < allBlocks.size() && (PlayerInventory::HOTBAR_SIZE + i) < PlayerInventory::TOTAL_SLOTS; i++)
            {
                appCtx.inventory.slots[PlayerInventory::HOTBAR_SIZE + i] = { allBlocks[i], 1 };
            }
        }
        SetGameState(window, appCtx, GameState::PLAYING); });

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

        if (appCtx.state == GameState::PLAYING)
        {
            RaycastResult target = world.Raycast(camera.Position, camera.Front, kBlockReachDistance);
            if (target.hit)
            {
                bool holdingLeft = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
                if (appCtx.mode == GameMode::SURVIVAL)
                {
                    // Flat 1.5x mining speed boost when holding any non-empty item/block in hand
                    float speedMult = appCtx.inventory.GetActiveStack().IsEmpty() ? 1.0f : 1.5f;
                    bool brokeBlock = blockBreaker.Update(holdingLeft, target.hitPos, target.blockId, deltaTime, speedMult);
                    if (brokeBlock)
                    {
                        particleSystem.SpawnBlockBreak(target.hitPos, target.blockId);
                        world.SetBlock(target.hitPos.x, target.hitPos.y, target.hitPos.z, BlockID::AIR);
                        if (target.blockId != BlockID::AIR)
                        {
                            appCtx.inventory.AddBlock(target.blockId, 1);
                        }
                    }
                    if (blockBreaker.IsBreaking())
                    {
                        shatterOverlay.Draw(blockBreaker.GetTargetPos(),
                                            blockBreaker.GetCrackStage(),
                                            view, projection, terrainAtlas);
                    }
                }
                else
                {
                    blockBreaker.Reset();
                }

                targetBox.Draw(target.hitPos, view, projection);
            }
            else
            {
                blockBreaker.Reset();
            }
        }
        else
        {
            blockBreaker.Reset();
        }

        // Update and draw block-breaking crumb particles
        particleSystem.Update(deltaTime);
        particleSystem.Draw(view, projection, terrainAtlas);

        // ================= 2D UI RENDERING =================
        double mouseX = 0.0, mouseY = 0.0;
        glfwGetCursorPos(window, &mouseX, &mouseY);

        uiManager.Render(g_screenWidth, g_screenHeight, mouseX, mouseY,
                         appCtx.state, appCtx.mode, appCtx.inventory, terrainAtlas,
                         currentFrame);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}