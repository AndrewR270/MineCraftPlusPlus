#include "BlockRegistry.h"

BlockRegistry::BlockRegistry()
{
    // Helper to calculate UVs from 16x16 atlas grid coordinates (col, row)
    auto getTileUV = [](int col, int row) -> UVCoord
    {
        float size = 0.0625f; // 1.0 / 16.0
        return {
            col * size,                // uMin
            1.0f - ((row + 1) * size), // vMin (inverted Y for OpenGL)
            (col + 1) * size,          // uMax
            1.0f - (row * size)        // vMax
        };
    };

    // 1. Dirt Block (col 2, row 0)
    UVCoord dirtUV = getTileUV(2, 0);
    blocks[BlockID::DIRT] = {
        BlockID::DIRT, "Dirt", false, true, false, dirtUV, dirtUV, dirtUV};

    // 2. Grass Block (Top: col 0, row 0; Bottom: dirt; Side: col 3, row 0)
    blocks[BlockID::GRASS] = {
        BlockID::GRASS, "Grass", true, true, false,
        getTileUV(0, 0), // Top (grayscale biome tint applied)
        dirtUV,          // Bottom
        getTileUV(3, 0)  // Side
    };

    // 3. Stone Block (col 1, row 0)
    UVCoord stoneUV = getTileUV(1, 0);
    blocks[BlockID::STONE] = {
        BlockID::STONE, "Stone", false, true, false, stoneUV, stoneUV, stoneUV};

    // 4. Bedrock Block (col 1, row 1)
    UVCoord bedrockUV = getTileUV(1, 1);
    blocks[BlockID::BEDROCK] = {
        BlockID::BEDROCK, "Bedrock", false, true, false, bedrockUV, bedrockUV, bedrockUV};

    // 5. Coal Ore (col 2, row 2)
    UVCoord coalUV = getTileUV(2, 2);
    blocks[BlockID::COAL_ORE] = {BlockID::COAL_ORE, "Coal Ore", false, true, false, coalUV, coalUV, coalUV};

    // 6. Iron Ore (col 1, row 2)
    UVCoord ironUV = getTileUV(1, 2);
    blocks[BlockID::IRON_ORE] = {BlockID::IRON_ORE, "Iron Ore", false, true, false, ironUV, ironUV, ironUV};

    // 7. Gold Ore (col 0, row 2)
    UVCoord goldUV = getTileUV(0, 2);
    blocks[BlockID::GOLD_ORE] = {BlockID::GOLD_ORE, "Gold Ore", false, true, false, goldUV, goldUV, goldUV};

    // 8. Lapis Ore (col 0, row 10)
    UVCoord lapisUV = getTileUV(0, 10);
    blocks[BlockID::LAPIS_ORE] = {BlockID::LAPIS_ORE, "Lapis Ore", false, true, false, lapisUV, lapisUV, lapisUV};

    // 9. Diamond Ore (col 2, row 3)
    UVCoord diamondUV = getTileUV(2, 3);
    blocks[BlockID::DIAMOND_ORE] = {BlockID::DIAMOND_ORE, "Diamond Ore", false, true, false, diamondUV, diamondUV, diamondUV};

    // 10. Redstone Ore (col 3, row 3)
    UVCoord redstoneUV = getTileUV(3, 3);
    blocks[BlockID::REDSTONE_ORE] = {BlockID::REDSTONE_ORE, "Redstone Ore", false, true, false, redstoneUV, redstoneUV, redstoneUV};

    // 11. Sand (col 2, row 1)
    UVCoord sandUV = getTileUV(2, 1);
    blocks[BlockID::SAND] = {BlockID::SAND, "Sand", false, true, false, sandUV, sandUV, sandUV};

    // 12. Sandstone (Top: col 0, row 11; Bottom: col 0, row 13; Side: col 0, row 12)
    blocks[BlockID::SANDSTONE] = {
        BlockID::SANDSTONE, "Sandstone", false, true, false,
        getTileUV(0, 11),
        getTileUV(0, 13),
        getTileUV(0, 12)};

    // 13. Gravel (col 3, row 1)
    UVCoord gravelUV = getTileUV(3, 1);
    blocks[BlockID::GRAVEL] = {BlockID::GRAVEL, "Gravel", false, true, false, gravelUV, gravelUV, gravelUV};

    // 14. Snow Block (col 2, row 4)
    UVCoord snowUV = getTileUV(2, 4);
    blocks[BlockID::SNOW] = {BlockID::SNOW, "Snow", false, true, false, snowUV, snowUV, snowUV};

    // 15. Snowy Grass Block (Top: snow; Bottom: dirt; Side: col 4, row 4)
    blocks[BlockID::SNOWY_GRASS] = {
        BlockID::SNOWY_GRASS, "Snowy Grass", false, true, false,
        snowUV,
        dirtUV,
        getTileUV(4, 4)};

    // 16. Ice (col 3, row 4)
    UVCoord iceUV = getTileUV(3, 4);
    blocks[BlockID::ICE] = {BlockID::ICE, "Ice", false, true, true, iceUV, iceUV, iceUV};

    // 17. Oak Log (Top/Bottom: col 5, row 1; Side: col 4, row 1)
    UVCoord logTopUV = getTileUV(5, 1);
    blocks[BlockID::OAK_LOG] = {
        BlockID::OAK_LOG, "Oak Log", false, true, false,
        logTopUV,
        logTopUV,
        getTileUV(4, 1)};

    // 18. Spruce Log (Top/Bottom: col 5, row 1; Side: col 4, row 7)
    blocks[BlockID::SPRUCE_LOG] = {
        BlockID::SPRUCE_LOG, "Spruce Log", false, true, false,
        logTopUV,
        logTopUV,
        getTileUV(4, 7)};

    // 19. Oak Leaves (col 5, row 3 = Fast/Opaque leaves)
    UVCoord oakLeavesUV = getTileUV(5, 3);
    blocks[BlockID::OAK_LEAVES] = {
        BlockID::OAK_LEAVES, "Oak Leaves", true, true, false,
        oakLeavesUV, oakLeavesUV, oakLeavesUV};

    // 20. Spruce Leaves (col 5, row 8 = Fast/Opaque leaves)
    UVCoord spruceLeavesUV = getTileUV(5, 8);
    blocks[BlockID::SPRUCE_LEAVES] = {
        BlockID::SPRUCE_LEAVES, "Spruce Leaves", true, true, false,
        spruceLeavesUV, spruceLeavesUV, spruceLeavesUV};

    // 21. Cactus (Top: col 5, row 4; Bottom: col 7, row 4; Side: col 6, row 4)
    blocks[BlockID::CACTUS] = {
        BlockID::CACTUS, "Cactus", false, true, false,
        getTileUV(5, 4),
        getTileUV(7, 4),
        getTileUV(6, 4)};

    // 22. Water (col 13, row 12)
    UVCoord waterUV = getTileUV(13, 12);
    blocks[BlockID::WATER] = {
        BlockID::WATER, "Water", false, false, true,
        waterUV, waterUV, waterUV};

    // 23. Lava (col 13, row 14)
    UVCoord lavaUV = getTileUV(13, 14);
    blocks[BlockID::LAVA] = {
        BlockID::LAVA, "Lava", false, false, false,
        lavaUV, lavaUV, lavaUV};

    // --- Classic Alpha & Village Blocks ---

    // 24. Cobblestone (col 0, row 1)
    UVCoord cobbleUV = getTileUV(0, 1);
    blocks[BlockID::COBBLESTONE] = {
        BlockID::COBBLESTONE, "Cobblestone", false, true, false, cobbleUV, cobbleUV, cobbleUV};

    // 25. Mossy Cobblestone (col 4, row 2)
    UVCoord mossyCobbleUV = getTileUV(4, 2);
    blocks[BlockID::MOSSY_COBBLESTONE] = {
        BlockID::MOSSY_COBBLESTONE, "Mossy Cobblestone", false, true, false, mossyCobbleUV, mossyCobbleUV, mossyCobbleUV};

    // 26. Oak Planks (col 4, row 0) — the single classic plank type in Alpha
    UVCoord planksUV = getTileUV(4, 0);
    blocks[BlockID::OAK_PLANKS] = {
        BlockID::OAK_PLANKS, "Oak Planks", false, true, false, planksUV, planksUV, planksUV};

    // 27. Birch Log (Top/Bottom: col 5, row 1; Side: col 5, row 7)
    blocks[BlockID::BIRCH_LOG] = {
        BlockID::BIRCH_LOG, "Birch Log", false, true, false,
        logTopUV, logTopUV, getTileUV(5, 7)};

    // 28. Bricks (col 7, row 0)
    UVCoord bricksUV = getTileUV(7, 0);
    blocks[BlockID::BRICKS] = {
        BlockID::BRICKS, "Bricks", false, true, false, bricksUV, bricksUV, bricksUV};

    // 29. Glass (col 1, row 3)
    UVCoord glassUV = getTileUV(1, 3);
    blocks[BlockID::GLASS] = {
        BlockID::GLASS, "Glass", false, true, true, glassUV, glassUV, glassUV};

    // 30. Clay (col 8, row 4)
    UVCoord clayUV = getTileUV(8, 4);
    blocks[BlockID::CLAY] = {
        BlockID::CLAY, "Clay", false, true, false, clayUV, clayUV, clayUV};

    // 31. Bookshelf (Top/Bottom: planks; Side: col 3, row 2) — great for village libraries
    blocks[BlockID::BOOKSHELF] = {
        BlockID::BOOKSHELF, "Bookshelf", false, true, false,
        planksUV, planksUV, getTileUV(3, 2)};

    // 32. Crafting Table (Top: col 11, row 2; Bottom: planks; Side: col 11, row 3)
    blocks[BlockID::CRAFTING_TABLE] = {
        BlockID::CRAFTING_TABLE, "Crafting Table", false, true, false,
        getTileUV(11, 2), planksUV, getTileUV(11, 3)};

    // 33. Furnace (Top/Bottom: stone; Side: col 12, row 2)
    blocks[BlockID::FURNACE] = {
        BlockID::FURNACE, "Furnace", false, true, false,
        stoneUV, stoneUV, getTileUV(12, 2)};

    // 34. Stone Bricks (col 6, row 3)
    UVCoord stoneBricksUV = getTileUV(6, 3);
    blocks[BlockID::STONE_BRICKS] = {
        BlockID::STONE_BRICKS, "Stone Bricks", false, true, false, stoneBricksUV, stoneBricksUV, stoneBricksUV};

    // 35. Smooth Stone Slab (Top/Bottom: col 6, row 0; Side: col 5, row 0)
    UVCoord slabTopUV = getTileUV(6, 0);
    blocks[BlockID::SMOOTH_STONE_SLAB] = {
        BlockID::SMOOTH_STONE_SLAB, "Smooth Stone Slab", false, true, false,
        slabTopUV, slabTopUV, getTileUV(5, 0)};

    // 36. Farmland (Top: col 7, row 5; Bottom/Side: dirt)
    blocks[BlockID::FARMLAND] = {
        BlockID::FARMLAND, "Farmland", false, true, false,
        getTileUV(7, 5), dirtUV, dirtUV};

    // 37. Pumpkin (Top/Bottom: col 6, row 6; Side: col 6, row 7)
    UVCoord pumpkinTopUV = getTileUV(6, 6);
    blocks[BlockID::PUMPKIN] = {
        BlockID::PUMPKIN, "Pumpkin", false, true, false,
        pumpkinTopUV, pumpkinTopUV, getTileUV(6, 7)};

    // 38. Iron Block (col 6, row 1)
    UVCoord ironBlockUV = getTileUV(6, 1);
    blocks[BlockID::IRON_BLOCK] = {
        BlockID::IRON_BLOCK, "Iron Block", false, true, false, ironBlockUV, ironBlockUV, ironBlockUV};

    // 39. Gold Block (col 7, row 1)
    UVCoord goldBlockUV = getTileUV(7, 1);
    blocks[BlockID::GOLD_BLOCK] = {
        BlockID::GOLD_BLOCK, "Gold Block", false, true, false, goldBlockUV, goldBlockUV, goldBlockUV};

    // 40. Diamond Block (col 8, row 1)
    UVCoord diamondBlockUV = getTileUV(8, 1);
    blocks[BlockID::DIAMOND_BLOCK] = {
        BlockID::DIAMOND_BLOCK, "Diamond Block", false, true, false, diamondBlockUV, diamondBlockUV, diamondBlockUV};

    // 41. Lapis Block (col 0, row 9)
    UVCoord lapisBlockUV = getTileUV(0, 9);
    blocks[BlockID::LAPIS_BLOCK] = {
        BlockID::LAPIS_BLOCK, "Lapis Block", false, true, false, lapisBlockUV, lapisBlockUV, lapisBlockUV};

    // 42. Chest (Top/Bottom: col 9, row 1; Side: col 11, row 1)
    UVCoord chestTopUV = getTileUV(9, 1);
    blocks[BlockID::CHEST] = {
        BlockID::CHEST, "Chest", false, true, false,
        chestTopUV, chestTopUV, getTileUV(11, 1)};

    // 43. Melon (Top/Bottom: col 9, row 8; Side: col 8, row 8)
    UVCoord melonTopUV = getTileUV(9, 8);
    blocks[BlockID::MELON] = {
        BlockID::MELON, "Melon", false, true, false,
        melonTopUV, melonTopUV, getTileUV(8, 8)};

    // 44. Wool (col 0, row 4 = white wool)
    UVCoord woolUV = getTileUV(0, 4);
    blocks[BlockID::WOOL] = {
        BlockID::WOOL, "Wool", false, true, false, woolUV, woolUV, woolUV};

    // 45. Oak Stairs (uses oak planks texture)
    blocks[BlockID::OAK_STAIRS] = {
        BlockID::OAK_STAIRS, "Oak Stairs", false, true, false, planksUV, planksUV, planksUV};

    // 46. Cobblestone Stairs (uses cobblestone texture)
    blocks[BlockID::COBBLESTONE_STAIRS] = {
        BlockID::COBBLESTONE_STAIRS, "Cobblestone Stairs", false, true, false, cobbleUV, cobbleUV, cobbleUV};

    // Per-block hand-mining durations in seconds (-1.0f = unbreakable / non-mineable)
    breakTimes[BlockID::AIR] = -1.0f;
    breakTimes[BlockID::DIRT] = 0.50f;
    breakTimes[BlockID::GRASS] = 0.60f;
    breakTimes[BlockID::STONE] = 1.50f;
    breakTimes[BlockID::BEDROCK] = -1.0f;
    breakTimes[BlockID::COAL_ORE] = 3.00f;
    breakTimes[BlockID::IRON_ORE] = 3.00f;
    breakTimes[BlockID::GOLD_ORE] = 3.00f;
    breakTimes[BlockID::LAPIS_ORE] = 3.00f;
    breakTimes[BlockID::DIAMOND_ORE] = 3.00f;
    breakTimes[BlockID::REDSTONE_ORE] = 3.00f;
    breakTimes[BlockID::SAND] = 0.50f;
    breakTimes[BlockID::SANDSTONE] = 0.80f;
    breakTimes[BlockID::GRAVEL] = 0.60f;
    breakTimes[BlockID::SNOW] = 0.20f;
    breakTimes[BlockID::SNOWY_GRASS] = 0.60f;
    breakTimes[BlockID::ICE] = 0.50f;
    breakTimes[BlockID::OAK_LOG] = 2.00f;
    breakTimes[BlockID::SPRUCE_LOG] = 2.00f;
    breakTimes[BlockID::OAK_LEAVES] = 0.20f;
    breakTimes[BlockID::SPRUCE_LEAVES] = 0.20f;
    breakTimes[BlockID::CACTUS] = 0.40f;
    breakTimes[BlockID::WATER] = -1.0f;
    breakTimes[BlockID::LAVA] = -1.0f;

    breakTimes[BlockID::COBBLESTONE] = 2.00f;
    breakTimes[BlockID::MOSSY_COBBLESTONE] = 2.00f;
    breakTimes[BlockID::OAK_PLANKS] = 2.00f;
    breakTimes[BlockID::BIRCH_LOG] = 2.00f;
    breakTimes[BlockID::BRICKS] = 2.00f;
    breakTimes[BlockID::GLASS] = 0.30f;
    breakTimes[BlockID::CLAY] = 0.60f;
    breakTimes[BlockID::BOOKSHELF] = 1.50f;
    breakTimes[BlockID::CRAFTING_TABLE] = 2.50f;
    breakTimes[BlockID::FURNACE] = 3.50f;
    breakTimes[BlockID::STONE_BRICKS] = 1.50f;
    breakTimes[BlockID::SMOOTH_STONE_SLAB] = 2.00f;
    breakTimes[BlockID::FARMLAND] = 0.60f;
    breakTimes[BlockID::PUMPKIN] = 1.00f;
    breakTimes[BlockID::IRON_BLOCK] = 5.00f;
    breakTimes[BlockID::GOLD_BLOCK] = 3.00f;
    breakTimes[BlockID::DIAMOND_BLOCK] = 5.00f;
    breakTimes[BlockID::LAPIS_BLOCK] = 3.00f;
    breakTimes[BlockID::CHEST] = 2.50f;
    breakTimes[BlockID::MELON] = 1.00f;
    breakTimes[BlockID::WOOL] = 0.80f;
    breakTimes[BlockID::OAK_STAIRS] = 2.00f;
    breakTimes[BlockID::COBBLESTONE_STAIRS] = 2.00f;
}

BlockRegistry &BlockRegistry::GetInstance()
{
    static BlockRegistry instance;
    return instance;
}

const BlockData &BlockRegistry::GetBlock(BlockID id) const
{
    return blocks.at(id);
}

float BlockRegistry::GetBreakTime(BlockID id) const
{
    auto it = breakTimes.find(id);
    if (it != breakTimes.end())
    {
        return it->second;
    }
    return 1.0f;
}

void BlockRegistry::SetBreakTime(BlockID id, float seconds)
{
    breakTimes[id] = seconds;
}