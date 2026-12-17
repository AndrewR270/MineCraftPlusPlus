#ifndef BLOCK_H
#define BLOCK_H

#include <cstdint>
#include <glm.hpp>

enum class BlockID : uint8_t
{
    AIR = 0,
    DIRT = 1,
    GRASS = 2,
    STONE = 3,
    BEDROCK = 4,
    COAL_ORE = 5,
    IRON_ORE = 6,
    GOLD_ORE = 7,
    LAPIS_ORE = 8,
    DIAMOND_ORE = 9,
    REDSTONE_ORE = 10,
    SAND = 11,
    SANDSTONE = 12,
    GRAVEL = 13,
    SNOW = 14,
    SNOWY_GRASS = 15,
    ICE = 16,
    OAK_LOG = 17,
    SPRUCE_LOG = 18,
    OAK_LEAVES = 19,
    SPRUCE_LEAVES = 20,
    CACTUS = 21,
    WATER = 22,
    LAVA = 23,

    // --- Classic Alpha & Village Blocks ---
    COBBLESTONE = 24,
    MOSSY_COBBLESTONE = 25,
    OAK_PLANKS = 26,
    BIRCH_LOG = 27,
    BRICKS = 28,
    GLASS = 29,
    CLAY = 30,
    BOOKSHELF = 31,
    CRAFTING_TABLE = 32,
    FURNACE = 33,
    STONE_BRICKS = 34,
    SMOOTH_STONE_SLAB = 35,
    FARMLAND = 36,
    PUMPKIN = 37,
    IRON_BLOCK = 38,
    GOLD_BLOCK = 39,
    DIAMOND_BLOCK = 40,
    LAPIS_BLOCK = 41,
    CHEST = 42,
    MELON = 43,
    WOOL = 44,
    OAK_STAIRS = 45,
    COBBLESTONE_STAIRS = 46
};

struct UVCoord
{
    float uMin, vMin, uMax, vMax;
};

struct BlockData
{
    BlockID id;
    const char *name;
    bool hasGrassTint;
    bool isSolid;
    bool isTransparent;

    // Atlas UV coordinates per face direction
    UVCoord top;
    UVCoord bottom;
    UVCoord side;
};

#endif