#ifndef CHUNK_H
#define CHUNK_H

#include "Block.h"
#include "graphics/Mesh.h"
#include <vector>
#include <memory>

class World;

const int CHUNK_WIDTH = 16;
const int CHUNK_HEIGHT = 128; // Java 1.0 standard height limit
const int CHUNK_DEPTH = 16;
const int SEA_LEVEL = 62;

enum class Biome : uint8_t {
    PLAINS = 0,
    FOREST = 1,
    DESERT = 2,
    MOUNTAINS = 3,
    SNOWY_FOREST = 4,
    OCEAN = 5
};

class Chunk {
public:
    BlockID blocks[CHUNK_WIDTH][CHUNK_HEIGHT][CHUNK_DEPTH];

    Chunk(int chunkX, int chunkZ, unsigned int seed);

    BlockID GetBlock(int x, int y, int z) const;
    void SetBlock(int x, int y, int z, BlockID id);

    // Generates mesh using World for cross-chunk face culling and caches it on the GPU
    void BuildMesh(const World& world);
    void DrawOpaque() const;
    void DrawTransparent() const;

    int GetChunkX() const { return m_chunkX; }
    int GetChunkZ() const { return m_chunkZ; }
    size_t GetQuadCount() const { return m_quadCount; }

private:
    int m_chunkX;
    int m_chunkZ;
    std::unique_ptr<Mesh> m_opaqueMesh;
    std::unique_ptr<Mesh> m_transparentMesh;
    size_t m_quadCount = 0;

    void GenerateMeshData(const World& world, std::vector<float>& opaqueVerts, std::vector<float>& transparentVerts) const;
};

#endif