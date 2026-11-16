#include "Chunk.h"
#include "World.h"
#include "BlockRegistry.h"
#include "FastNoiseLite.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>

// ============================================================================
// WORLD, BIOME & CAVE GENERATION TUNING PARAMETERS
// ============================================================================
static float WORLD_TERRAIN_FREQ = 0.012f;      // Controls width of base hills
static float BIOME_CLIMATE_FREQ = 0.004f;      // Controls scale of biome regions
static float CAVE_FREQ_XZ = 0.015f;            // Controls horizontal scale of caves
static float CAVE_FREQ_Y = 0.025f;             // Controls vertical scale of caves
static float CAVE_DENSITY_THRESHOLD = 0.0025f; // Controls tunnel thickness
// ============================================================================

struct ChunkRNG
{
    unsigned int state;
    ChunkRNG(int cx, int cz, int salt, unsigned int worldSeed)
    {
        state = worldSeed ^ (cx * 73856093) ^ (cz * 19349663) ^ (salt * 83492791);
    }
    int NextInt(int max)
    {
        state = state * 1103515245 + 12345;
        return static_cast<int>((state >> 16) % max);
    }
    float NextFloat()
    {
        state = state * 1103515245 + 12345;
        return static_cast<float>((state >> 16) & 0xFFFF) / 65535.0f;
    }
};

static int GetSurfaceNoise(int x, int z, unsigned int seed)
{
    unsigned int n = x * 73856093 + z * 19349663 + seed * 83492791;
    n = (n ^ (n >> 13)) * 1274126177;
    return static_cast<int>((n >> 16) % 3);
}

static Biome DetermineBiome(float temp, float humidity, float continentalness)
{
    if (continentalness < -0.25f) {
        return Biome::OCEAN;
    }
    if (temp < -0.2f) {
        return Biome::SNOWY_FOREST;
    }
    if (temp > 0.25f && humidity < 0.0f) {
        return Biome::DESERT;
    }
    if (continentalness > 0.35f) {
        return Biome::MOUNTAINS;
    }
    return Biome::PLAINS;
}

Chunk::Chunk(int chunkX, int chunkZ, unsigned int seed)
    : m_chunkX(chunkX), m_chunkZ(chunkZ)
{
    FastNoiseLite terrainNoise;
    terrainNoise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    terrainNoise.SetFrequency(WORLD_TERRAIN_FREQ);
    terrainNoise.SetSeed(static_cast<int>(seed));

    FastNoiseLite detailNoise;
    detailNoise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    detailNoise.SetFrequency(0.04f);
    detailNoise.SetSeed(static_cast<int>(seed + 7));

    FastNoiseLite tempNoise;
    tempNoise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    tempNoise.SetFrequency(BIOME_CLIMATE_FREQ);
    tempNoise.SetSeed(static_cast<int>(seed + 201));

    FastNoiseLite humidityNoise;
    humidityNoise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    humidityNoise.SetFrequency(BIOME_CLIMATE_FREQ);
    humidityNoise.SetSeed(static_cast<int>(seed + 307));

    FastNoiseLite continentalNoise;
    continentalNoise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    continentalNoise.SetFrequency(BIOME_CLIMATE_FREQ * 0.8f);
    continentalNoise.SetSeed(static_cast<int>(seed + 409));

    FastNoiseLite caveNoise1;
    caveNoise1.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    caveNoise1.SetFrequency(1.0f);
    caveNoise1.SetSeed(static_cast<int>(seed + 1));

    FastNoiseLite caveNoise2;
    caveNoise2.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    caveNoise2.SetFrequency(1.0f);
    caveNoise2.SetSeed(static_cast<int>(seed + 99));

    int heightMap[CHUNK_WIDTH + 2][CHUNK_DEPTH + 2];
    Biome biomeMap[CHUNK_WIDTH + 2][CHUNK_DEPTH + 2];

    for (int x = -1; x <= CHUNK_WIDTH; x++)
    {
        for (int z = -1; z <= CHUNK_DEPTH; z++)
        {
            float worldX = static_cast<float>(chunkX * CHUNK_WIDTH + x);
            float worldZ = static_cast<float>(chunkZ * CHUNK_DEPTH + z);

            float temp = tempNoise.GetNoise(worldX, worldZ);
            float humidity = humidityNoise.GetNoise(worldX, worldZ);
            float cont = continentalNoise.GetNoise(worldX, worldZ);
            Biome b = DetermineBiome(temp, humidity, cont);
            biomeMap[x + 1][z + 1] = b;

            float baseNoise = terrainNoise.GetNoise(worldX, worldZ);
            float fineNoise = detailNoise.GetNoise(worldX, worldZ);

            float height = 64.0f;
            if (b == Biome::OCEAN || cont < -0.15f) {
                // Smooth transition into ocean basins
                height = 54.0f + (cont + 0.25f) * 28.0f + baseNoise * 4.0f;
            } else if (b == Biome::MOUNTAINS) {
                // Dramatic peaks with rugged ridges
                float mountainFactor = std::max(0.0f, (cont - 0.25f) * 2.5f);
                height = 66.0f + baseNoise * 16.0f + std::abs(fineNoise) * 18.0f * mountainFactor;
            } else if (b == Biome::DESERT) {
                // Rolling sand dunes
                height = 64.0f + baseNoise * 7.0f + fineNoise * 2.0f;
            } else if (b == Biome::SNOWY_FOREST) {
                // Gentle forested hills
                height = 65.0f + baseNoise * 10.0f + fineNoise * 3.0f;
            } else {
                // Plains
                height = 64.0f + baseNoise * 6.0f + fineNoise * 2.0f;
            }

            heightMap[x + 1][z + 1] = std::clamp(static_cast<int>(height), 8, CHUNK_HEIGHT - 16);
        }
    }

    bool isSolidBlock[CHUNK_WIDTH][CHUNK_HEIGHT][CHUNK_DEPTH] = {{{false}}};
    ChunkRNG bedrockRng(chunkX, chunkZ, 55, seed);

    // Pass 1: Base Stone Terrain, Bedrock, Caves, and Sea Water
    for (int x = 0; x < CHUNK_WIDTH; x++)
    {
        for (int z = 0; z < CHUNK_DEPTH; z++)
        {
            float worldX = static_cast<float>(chunkX * CHUNK_WIDTH + x);
            float worldZ = static_cast<float>(chunkZ * CHUNK_DEPTH + z);
            int surfaceHeight = heightMap[x + 1][z + 1];
            Biome biome = biomeMap[x + 1][z + 1];

            for (int y = 0; y < CHUNK_HEIGHT; y++)
            {
                if (y == 0)
                {
                    blocks[x][y][z] = BlockID::BEDROCK;
                    isSolidBlock[x][y][z] = true;
                }
                else if (y < 5)
                {
                    bool isBedrock = (bedrockRng.NextInt(y + 1) == 0) || (y == 1);
                    blocks[x][y][z] = isBedrock ? BlockID::BEDROCK : BlockID::STONE;
                    isSolidBlock[x][y][z] = true;
                }
                else if (y > surfaceHeight)
                {
                    if (y <= SEA_LEVEL)
                    {
                        // Freeze top layer of water in snowy biomes
                        if (y == SEA_LEVEL && biome == Biome::SNOWY_FOREST)
                        {
                            blocks[x][y][z] = BlockID::ICE;
                            isSolidBlock[x][y][z] = true;
                        }
                        else
                        {
                            blocks[x][y][z] = BlockID::WATER;
                            isSolidBlock[x][y][z] = false;
                        }
                    }
                    else
                    {
                        blocks[x][y][z] = BlockID::AIR;
                        isSolidBlock[x][y][z] = false;
                    }
                }
                else
                {
                    float sampleX = worldX * CAVE_FREQ_XZ;
                    float sampleY = static_cast<float>(y) * CAVE_FREQ_Y;
                    float sampleZ = worldZ * CAVE_FREQ_XZ;

                    float n1 = caveNoise1.GetNoise(sampleX, sampleY, sampleZ);
                    float n2 = caveNoise2.GetNoise(sampleX + 43.5f, sampleY + 43.5f, sampleZ + 43.5f);
                    float tubeVal = (n1 * n1) + (n2 * n2);

                    // Prevent caves from flooding directly into the ocean floor
                    bool nearOcean = (surfaceHeight < SEA_LEVEL && y > surfaceHeight - 4);
                    bool isCave = (!nearOcean) && (tubeVal < CAVE_DENSITY_THRESHOLD);

                    if (isCave)
                    {
                        blocks[x][y][z] = BlockID::AIR;
                        isSolidBlock[x][y][z] = false;
                    }
                    else
                    {
                        blocks[x][y][z] = BlockID::STONE;
                        isSolidBlock[x][y][z] = true;
                    }
                }
            }

            // Pass 2: Biome-Specific Surface Topsoil & Sub-strata
            int soilDepth = 3 + GetSurfaceNoise(static_cast<int>(worldX), static_cast<int>(worldZ), seed);
            int hL = heightMap[x][z + 1];
            int hR = heightMap[x + 2][z + 1];
            int hD = heightMap[x + 1][z];
            int hU = heightMap[x + 1][z + 2];
            int slope = std::max({std::abs(surfaceHeight - hL), std::abs(surfaceHeight - hR),
                                  std::abs(surfaceHeight - hD), std::abs(surfaceHeight - hU)});

            for (int y = CHUNK_HEIGHT - 1; y >= 0; y--)
            {
                if (isSolidBlock[x][y][z] && blocks[x][y][z] == BlockID::STONE)
                {
                    BlockID topBlock = BlockID::GRASS;
                    BlockID subBlock = BlockID::DIRT;

                    if (y < SEA_LEVEL - 1)
                    {
                        // Seafloor & riverbeds
                        topBlock = (biome == Biome::DESERT) ? BlockID::SAND : BlockID::GRAVEL;
                        subBlock = BlockID::SAND;
                    }
                    else if (y <= SEA_LEVEL + 2 && biome != Biome::MOUNTAINS && biome != Biome::SNOWY_FOREST)
                    {
                        // Sandy beaches along coastlines
                        topBlock = BlockID::SAND;
                        subBlock = BlockID::SAND;
                    }
                    else if (biome == Biome::DESERT)
                    {
                        topBlock = BlockID::SAND;
                        subBlock = BlockID::SANDSTONE;
                    }
                    else if (biome == Biome::SNOWY_FOREST)
                    {
                        topBlock = (slope > 2) ? BlockID::STONE : BlockID::SNOWY_GRASS;
                        subBlock = (slope > 2) ? BlockID::STONE : BlockID::DIRT;
                    }
                    else if (biome == Biome::MOUNTAINS)
                    {
                        if (y > 92) {
                            topBlock = BlockID::SNOW;
                            subBlock = BlockID::STONE;
                        } else if (y > 78 || slope > 2) {
                            topBlock = BlockID::STONE;
                            subBlock = BlockID::STONE;
                        } else {
                            topBlock = BlockID::GRASS;
                            subBlock = BlockID::DIRT;
                        }
                    }
                    else
                    {
                        // Plains
                        topBlock = (slope > 2) ? BlockID::STONE : BlockID::GRASS;
                        subBlock = (slope > 2) ? BlockID::STONE : BlockID::DIRT;
                    }

                    blocks[x][y][z] = topBlock;

                    for (int dy = 1; dy <= soilDepth && (y - dy) >= 0; dy++)
                    {
                        if (blocks[x][y - dy][z] == BlockID::STONE)
                        {
                            blocks[x][y - dy][z] = subBlock;
                        }
                        else
                        {
                            break;
                        }
                    }
                    break;
                }
            }
        }
    }

    // Pass 3: Ore Vein Generator
    auto placeOreVein = [&](BlockID oreId, int veins, int size, int minY, int maxY, int salt)
    {
        ChunkRNG rng(chunkX, chunkZ, salt, seed);
        for (int i = 0; i < veins; i++)
        {
            float xCoord = static_cast<float>(rng.NextInt(CHUNK_WIDTH));
            float yCoord = static_cast<float>(minY + rng.NextInt(maxY - minY));
            float zCoord = static_cast<float>(rng.NextInt(CHUNK_DEPTH));

            for (int j = 0; j < size; j++)
            {
                float angle1 = rng.NextFloat() * 3.14159f * 2.0f;
                float yOffset = (rng.NextFloat() - 0.5f) * 2.0f;

                xCoord += sinf(angle1) * cosf(yOffset);
                yOffset += (rng.NextFloat() - 0.5f) * 0.5f;
                zCoord += cosf(angle1) * cosf(yOffset);

                int bx = static_cast<int>(roundf(xCoord));
                int by = static_cast<int>(roundf(yCoord));
                int bz = static_cast<int>(roundf(zCoord));

                if (bx >= 0 && bx < CHUNK_WIDTH && by >= minY && by < maxY && bz >= 0 && bz < CHUNK_DEPTH)
                {
                    if (blocks[bx][by][bz] == BlockID::STONE)
                    {
                        blocks[bx][by][bz] = oreId;
                    }
                }
            }
        }
    };

    placeOreVein(BlockID::COAL_ORE, 8, 17, 5, 128, 101);
    placeOreVein(BlockID::IRON_ORE, 6, 8, 5, 64, 102);
    placeOreVein(BlockID::GOLD_ORE, 2, 8, 5, 32, 103);
    placeOreVein(BlockID::LAPIS_ORE, 2, 6, 5, 32, 104);
    placeOreVein(BlockID::REDSTONE_ORE, 3, 8, 5, 16, 105);
    placeOreVein(BlockID::DIAMOND_ORE, 1, 7, 5, 16, 106);

    // Pass 4: Surface Vegetation & Trees (Keep 2-block margin inside chunk to stay thread-safe)
    ChunkRNG featureRng(chunkX, chunkZ, 777, seed);
    int attempts = 14;
    for (int i = 0; i < attempts; i++)
    {
        int lx = 2 + featureRng.NextInt(CHUNK_WIDTH - 4);
        int lz = 2 + featureRng.NextInt(CHUNK_DEPTH - 4);
        int surfaceY = heightMap[lx + 1][lz + 1];
        Biome biome = biomeMap[lx + 1][lz + 1];

        if (surfaceY <= SEA_LEVEL + 1 || surfaceY >= CHUNK_HEIGHT - 12) continue;
        BlockID ground = blocks[lx][surfaceY][lz];

        // Desert Cacti
        if (biome == Biome::DESERT && ground == BlockID::SAND)
        {
            if (featureRng.NextInt(5) == 0)
            {
                // Ensure 4-cardinal neighbors are clear so cacti don't touch blocks
                if (blocks[lx + 1][surfaceY + 1][lz] == BlockID::AIR &&
                    blocks[lx - 1][surfaceY + 1][lz] == BlockID::AIR &&
                    blocks[lx][surfaceY + 1][lz + 1] == BlockID::AIR &&
                    blocks[lx][surfaceY + 1][lz - 1] == BlockID::AIR)
                {
                    int cactusHeight = 2 + featureRng.NextInt(2);
                    for (int cy = 1; cy <= cactusHeight; cy++)
                    {
                        blocks[lx][surfaceY + cy][lz] = BlockID::CACTUS;
                    }
                }
            }
        }
        // Snowy Spruce Trees
        else if (biome == Biome::SNOWY_FOREST && ground == BlockID::SNOWY_GRASS)
        {
            if (featureRng.NextInt(2) == 0)
            {
                int trunkHeight = 6 + featureRng.NextInt(3);
                // Conical spruce canopy
                for (int ly = surfaceY + 2; ly <= surfaceY + trunkHeight + 1; ly++)
                {
                    int distFromTop = (surfaceY + trunkHeight + 1) - ly;
                    int radius = (distFromTop == 0) ? 0 : ((distFromTop % 2 == 1) ? 1 : 2);
                    for (int dx = -radius; dx <= radius; dx++)
                    {
                        for (int dz = -radius; dz <= radius; dz++)
                        {
                            if (std::abs(dx) == radius && std::abs(dz) == radius && radius > 0) continue;
                            int bx = lx + dx;
                            int bz = lz + dz;
                            if (bx >= 0 && bx < CHUNK_WIDTH && bz >= 0 && bz < CHUNK_DEPTH)
                            {
                                if (blocks[bx][ly][bz] == BlockID::AIR)
                                {
                                    blocks[bx][ly][bz] = BlockID::SPRUCE_LEAVES;
                                }
                            }
                        }
                    }
                }
                for (int ty = 1; ty <= trunkHeight; ty++)
                {
                    blocks[lx][surfaceY + ty][lz] = BlockID::SPRUCE_LOG;
                }
            }
        }
        // Plains & Mountain Oak Trees
        else if ((biome == Biome::PLAINS || biome == Biome::MOUNTAINS) && ground == BlockID::GRASS)
        {
            int spawnChance = (biome == Biome::PLAINS) ? 6 : 8;
            if (featureRng.NextInt(spawnChance) == 0)
            {
                int trunkHeight = 4 + featureRng.NextInt(2);
                for (int ly = surfaceY + trunkHeight - 2; ly <= surfaceY + trunkHeight + 1; ly++)
                {
                    int radius = (ly >= surfaceY + trunkHeight) ? 1 : 2;
                    for (int dx = -radius; dx <= radius; dx++)
                    {
                        for (int dz = -radius; dz <= radius; dz++)
                        {
                            if (std::abs(dx) == radius && std::abs(dz) == radius && featureRng.NextInt(2) == 0) continue;
                            int bx = lx + dx;
                            int bz = lz + dz;
                            if (bx >= 0 && bx < CHUNK_WIDTH && bz >= 0 && bz < CHUNK_DEPTH)
                            {
                                if (blocks[bx][ly][bz] == BlockID::AIR)
                                {
                                    blocks[bx][ly][bz] = BlockID::OAK_LEAVES;
                                }
                            }
                        }
                    }
                }
                for (int ty = 1; ty <= trunkHeight; ty++)
                {
                    blocks[lx][surfaceY + ty][lz] = BlockID::OAK_LOG;
                }
            }
        }
    }
}

BlockID Chunk::GetBlock(int x, int y, int z) const
{
    if (x < 0 || x >= CHUNK_WIDTH || y < 0 || y >= CHUNK_HEIGHT || z < 0 || z >= CHUNK_DEPTH)
        return BlockID::AIR;
    return blocks[x][y][z];
}

void Chunk::SetBlock(int x, int y, int z, BlockID id)
{
    if (x >= 0 && x < CHUNK_WIDTH && y >= 0 && y < CHUNK_HEIGHT && z >= 0 && z < CHUNK_DEPTH)
    {
        blocks[x][y][z] = id;
    }
}

void Chunk::BuildMesh(const World &world)
{
    std::vector<float> opaqueVertices;
    std::vector<float> transparentVertices;
    GenerateMeshData(world, opaqueVertices, transparentVertices);

    m_quadCount = (opaqueVertices.size() + transparentVertices.size()) / (7 * 6);

    if (!opaqueVertices.empty())
    {
        m_opaqueMesh = std::make_unique<Mesh>(opaqueVertices.data(), opaqueVertices.size() * sizeof(float), opaqueVertices.size() / 7);
    }
    else
    {
        m_opaqueMesh.reset();
    }

    if (!transparentVertices.empty())
    {
        m_transparentMesh = std::make_unique<Mesh>(transparentVertices.data(), transparentVertices.size() * sizeof(float), transparentVertices.size() / 7);
    }
    else
    {
        m_transparentMesh.reset();
    }
}

void Chunk::DrawOpaque() const
{
    if (m_opaqueMesh)
    {
        m_opaqueMesh->Draw();
    }
}

void Chunk::DrawTransparent() const
{
    if (m_transparentMesh)
    {
        m_transparentMesh->Draw();
    }
}

void Chunk::GenerateMeshData(const World &world, std::vector<float>& opaqueVerts, std::vector<float>& transparentVerts) const
{
    opaqueVerts.reserve(CHUNK_WIDTH * CHUNK_HEIGHT * CHUNK_DEPTH * 6 * 6 * 7 / 6);
    transparentVerts.reserve(CHUNK_WIDTH * CHUNK_HEIGHT * 6 * 6 * 7 / 4);

    const auto& registry = BlockRegistry::GetInstance();

    auto isCutout = [](BlockID id) -> bool {
        return id == BlockID::OAK_LEAVES || id == BlockID::SPRUCE_LEAVES || id == BlockID::CACTUS;
    };

    // Transparency & Cutout-aware face culling:
    auto shouldRenderFace = [&](BlockID currentId, const BlockData& currentData, BlockID neighborId) -> bool
    {
        if (neighborId == BlockID::AIR) return true;
        const BlockData& neighborData = registry.GetBlock(neighborId);

        if (!currentData.isTransparent)
        {
            return neighborData.isTransparent || isCutout(neighborId);
        }
        else
        {
            // Cull internal faces between identical transparent blocks (e.g., water-to-water and ice-to-ice across chunk boundaries)
            if (neighborId == currentId) return false;
            // Also cull water against ice and vice versa to eliminate internal lake seams
            if ((currentId == BlockID::WATER && neighborId == BlockID::ICE) || 
                (currentId == BlockID::ICE && neighborId == BlockID::WATER)) return false;

            return neighborData.isTransparent || isCutout(neighborId);
        }
    };

    auto getNeighborBlock = [&](int lx, int ly, int lz) -> BlockID
    {
        if (ly < 0 || ly >= CHUNK_HEIGHT)
            return BlockID::AIR;
        if (lx >= 0 && lx < CHUNK_WIDTH && lz >= 0 && lz < CHUNK_DEPTH)
        {
            return blocks[lx][ly][lz];
        }
        int worldX = m_chunkX * CHUNK_WIDTH + lx;
        int worldZ = m_chunkZ * CHUNK_DEPTH + lz;
        return world.GetBlock(worldX, ly, worldZ);
    };

    for (int x = 0; x < CHUNK_WIDTH; x++)
    {
        for (int y = 0; y < CHUNK_HEIGHT; y++)
        {
            for (int z = 0; z < CHUNK_DEPTH; z++)
            {
                BlockID currentId = blocks[x][y][z];
                if (currentId == BlockID::AIR)
                    continue;

                const BlockData &data = registry.GetBlock(currentId);
                std::vector<float>& vertices = data.isTransparent ? transparentVerts : opaqueVerts;

                // Apply biome tinting to Grass tops AND all leaf faces
                bool isLeaf = (currentId == BlockID::OAK_LEAVES || currentId == BlockID::SPRUCE_LEAVES);
                float topTintFlag = (currentId == BlockID::GRASS || isLeaf) ? 1.0f : 0.0f;
                float sideTintFlag = isLeaf ? 1.0f : 0.0f; // Leaves get tinted on all 6 faces; grass sides stay natural

                UVCoord t = data.top;
                UVCoord b = data.bottom;
                UVCoord s = data.side;

                float topY = (currentId == BlockID::WATER) ? (y + 0.375f) : (y + 0.5f);
                float sideExtent = (currentId == BlockID::CACTUS) ? 0.4375f : 0.5f;

                // 1. Right Face (+X)
                if (shouldRenderFace(currentId, data, getNeighborBlock(x + 1, y, z)))
                {
                    float faceVerts[] = {
                        x + sideExtent, topY,     z + 0.5f, 0.6f, s.uMax, s.vMax, sideTintFlag,
                        x + sideExtent, y - 0.5f, z + 0.5f, 0.6f, s.uMax, s.vMin, sideTintFlag,
                        x + sideExtent, y - 0.5f, z - 0.5f, 0.6f, s.uMin, s.vMin, sideTintFlag,
                        x + sideExtent, y - 0.5f, z - 0.5f, 0.6f, s.uMin, s.vMin, sideTintFlag,
                        x + sideExtent, topY,     z - 0.5f, 0.6f, s.uMin, s.vMax, sideTintFlag,
                        x + sideExtent, topY,     z + 0.5f, 0.6f, s.uMax, s.vMax, sideTintFlag};
                    vertices.insert(vertices.end(), std::begin(faceVerts), std::end(faceVerts));
                }

                // 2. Left Face (-X)
                if (shouldRenderFace(currentId, data, getNeighborBlock(x - 1, y, z)))
                {
                    float faceVerts[] = {
                        x - sideExtent, topY,     z - 0.5f, 0.6f, s.uMax, s.vMax, sideTintFlag,
                        x - sideExtent, y - 0.5f, z - 0.5f, 0.6f, s.uMax, s.vMin, sideTintFlag,
                        x - sideExtent, y - 0.5f, z + 0.5f, 0.6f, s.uMin, s.vMin, sideTintFlag,
                        x - sideExtent, y - 0.5f, z + 0.5f, 0.6f, s.uMin, s.vMin, sideTintFlag,
                        x - sideExtent, topY,     z + 0.5f, 0.6f, s.uMin, s.vMax, sideTintFlag,
                        x - sideExtent, topY,     z - 0.5f, 0.6f, s.uMax, s.vMax, sideTintFlag};
                    vertices.insert(vertices.end(), std::begin(faceVerts), std::end(faceVerts));
                }

                // 3. Top Face (+Y)
                if (shouldRenderFace(currentId, data, getNeighborBlock(x, y + 1, z)))
                {
                    float faceVerts[] = {
                        x + 0.5f, topY, z + 0.5f, 1.0f, t.uMax, t.vMax, topTintFlag,
                        x + 0.5f, topY, z - 0.5f, 1.0f, t.uMax, t.vMin, topTintFlag,
                        x - 0.5f, topY, z - 0.5f, 1.0f, t.uMin, t.vMin, topTintFlag,
                        x - 0.5f, topY, z - 0.5f, 1.0f, t.uMin, t.vMin, topTintFlag,
                        x - 0.5f, topY, z + 0.5f, 1.0f, t.uMin, t.vMax, topTintFlag,
                        x + 0.5f, topY, z + 0.5f, 1.0f, t.uMax, t.vMax, topTintFlag};
                    vertices.insert(vertices.end(), std::begin(faceVerts), std::end(faceVerts));
                }

                // 4. Bottom Face (-Y)
                if (shouldRenderFace(currentId, data, getNeighborBlock(x, y - 1, z)))
                {
                    float faceVerts[] = {
                        x + 0.5f, y - 0.5f, z + 0.5f, 0.4f, b.uMax, b.vMax, sideTintFlag,
                        x + 0.5f, y - 0.5f, z - 0.5f, 0.4f, b.uMax, b.vMin, sideTintFlag,
                        x - 0.5f, y - 0.5f, z - 0.5f, 0.4f, b.uMin, b.vMin, sideTintFlag,
                        x - 0.5f, y - 0.5f, z - 0.5f, 0.4f, b.uMin, b.vMin, sideTintFlag,
                        x - 0.5f, y - 0.5f, z + 0.5f, 0.4f, b.uMin, b.vMax, sideTintFlag,
                        x + 0.5f, y - 0.5f, z + 0.5f, 0.4f, b.uMax, b.vMax, sideTintFlag};
                    vertices.insert(vertices.end(), std::begin(faceVerts), std::end(faceVerts));
                }

                // 5. Front Face (+Z)
                if (shouldRenderFace(currentId, data, getNeighborBlock(x, y, z + 1)))
                {
                    float faceVerts[] = {
                        x - 0.5f, topY,     z + sideExtent, 0.8f, s.uMin, s.vMax, sideTintFlag,
                        x - 0.5f, y - 0.5f, z + sideExtent, 0.8f, s.uMin, s.vMin, sideTintFlag,
                        x + 0.5f, y - 0.5f, z + sideExtent, 0.8f, s.uMax, s.vMin, sideTintFlag,
                        x + 0.5f, y - 0.5f, z + sideExtent, 0.8f, s.uMax, s.vMin, sideTintFlag,
                        x + 0.5f, topY,     z + sideExtent, 0.8f, s.uMax, s.vMax, sideTintFlag,
                        x - 0.5f, topY,     z + sideExtent, 0.8f, s.uMin, s.vMax, sideTintFlag};
                    vertices.insert(vertices.end(), std::begin(faceVerts), std::end(faceVerts));
                }

                // 6. Back Face (-Z)
                if (shouldRenderFace(currentId, data, getNeighborBlock(x, y, z - 1)))
                {
                    float faceVerts[] = {
                        x + 0.5f, topY,     z - sideExtent, 0.8f, s.uMax, s.vMax, sideTintFlag,
                        x + 0.5f, y - 0.5f, z - sideExtent, 0.8f, s.uMax, s.vMin, sideTintFlag,
                        x - 0.5f, y - 0.5f, z - sideExtent, 0.8f, s.uMin, s.vMin, sideTintFlag,
                        x - 0.5f, y - 0.5f, z - sideExtent, 0.8f, s.uMin, s.vMin, sideTintFlag,
                        x - 0.5f, topY,     z - sideExtent, 0.8f, s.uMin, s.vMax, sideTintFlag,
                        x + 0.5f, topY,     z - sideExtent, 0.8f, s.uMax, s.vMax, sideTintFlag};
                    vertices.insert(vertices.end(), std::begin(faceVerts), std::end(faceVerts));
                }
            }
        }
    }
}