#pragma once
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <queue>
#include <utility>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <atomic>
#include <glm.hpp>
#include "Chunk.h"

struct RaycastResult
{
    bool hit = false;
    glm::ivec3 hitPos{0};
    glm::ivec3 placePos{0};
    glm::ivec3 normal{0};
    BlockID blockId = BlockID::AIR;
};

struct ChunkCoordHash
{
    template <class T1, class T2>
    size_t operator()(const std::pair<T1, T2> &p) const
    {
        auto h1 = std::hash<T1>{}(p.first);
        auto h2 = std::hash<T2>{}(p.second);
        return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
    }
};

using ChunkMap = std::unordered_map<std::pair<int, int>, std::unique_ptr<Chunk>, ChunkCoordHash>;
using ChunkSet = std::unordered_set<std::pair<int, int>, ChunkCoordHash>;

class World
{
public:
    World(unsigned int seed);
    ~World(); // Destructor handles clean shutdown of background worker threads

    void LoadArea(int centerChunkX, int centerChunkZ, int radius);
    void UpdateStreaming(int playerChunkX, int playerChunkZ, int loadRadius, int unloadRadius);
    void ProcessQueues(double maxGenTimeMs, double maxMeshTimeMs);

    BlockID GetBlock(int x, int y, int z) const;
    void SetBlock(int x, int y, int z, BlockID id);

    // 3D DDA raycast aligned with block centers at integer coordinates (spanning [p-0.5, p+0.5])
    RaycastResult Raycast(const glm::vec3 &origin, const glm::vec3 &direction, float maxDistance = 6.0f) const;

    Chunk *GetChunk(int cx, int cz) const;
    const ChunkMap &GetLoadedChunks() const { return m_chunks; }
    size_t GetTotalQuads() const;

    unsigned int GetSeed() const { return m_seed; }

private:
    unsigned int m_seed;
    ChunkMap m_chunks;

    // Thread-safe Generation Queue & Mutex
    std::queue<std::pair<int, int>> m_genQueue;
    std::mutex m_genMutex;
    ChunkSet m_generating;
    std::mutex m_generatingMutex;

    // Thread-safe Completed Chunks Queue (Passed from workers to main thread)
    std::queue<std::unique_ptr<Chunk>> m_completedQueue;
    std::mutex m_completedMutex;

    // Mesh Upload Queue (Main thread only)
    std::queue<std::pair<int, int>> m_meshQueue;

    // Background Worker Thread Pool
    std::vector<std::jthread> m_workers;
    std::atomic<bool> m_isRunning{true};
    std::condition_variable m_cv;

    void WorkerLoop();
    void GlobalToLocal(int worldX, int worldY, int worldZ, int &outCx, int &outCz, int &outLocalX, int &outLocalZ) const;
};