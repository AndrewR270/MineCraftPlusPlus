#include "World.h"
#include <cmath>
#include <vector>
#include <chrono>
#include <algorithm>

World::World(unsigned int seed) : m_seed(seed) {
    // Launch background worker threads matching hardware concurrency (defaulting to at least 2)
    unsigned int numThreads = std::max(2u, std::thread::hardware_concurrency() - 1);
    for (unsigned int i = 0; i < numThreads; ++i) {
        m_workers.emplace_back([this]() { WorkerLoop(); });
    }
}

World::~World() {
    // Signal workers to stop and wake them up from condition variable wait
    m_isRunning = false;
    m_cv.notify_all();
} // std::jthread automatically joins on destruction

// Background worker thread execution function
void World::WorkerLoop() {
    while (m_isRunning) {
        std::pair<int, int> coord;
        {
            std::unique_lock<std::mutex> lock(m_genMutex);
            m_cv.wait(lock, [this]() {
                return !m_genQueue.empty() || !m_isRunning;
            });

            if (!m_isRunning && m_genQueue.empty()) {
                return;
            }

            coord = m_genQueue.front();
            m_genQueue.pop();
        }

        // Heavy procedural generation (Perlin noise, caves, ores) runs off the main thread!
        auto newChunk = std::make_unique<Chunk>(coord.first, coord.second, m_seed);

        {
            std::lock_guard<std::mutex> lock(m_completedMutex);
            m_completedQueue.push(std::move(newChunk));
        }
    }
}

void World::GlobalToLocal(int worldX, int worldY, int worldZ, int& outCx, int& outCz, int& outLocalX, int& outLocalZ) const {
    outCx = (worldX >= 0) ? (worldX / CHUNK_WIDTH) : ((worldX - CHUNK_WIDTH + 1) / CHUNK_WIDTH);
    outCz = (worldZ >= 0) ? (worldZ / CHUNK_DEPTH) : ((worldZ - CHUNK_DEPTH + 1) / CHUNK_DEPTH);

    outLocalX = worldX - (outCx * CHUNK_WIDTH);
    outLocalZ = worldZ - (outCz * CHUNK_DEPTH);

    if (outLocalX < 0) outLocalX += CHUNK_WIDTH;
    if (outLocalZ < 0) outLocalZ += CHUNK_DEPTH;
}

void World::LoadArea(int centerChunkX, int centerChunkZ, int radius) {
    for (int x = -radius; x <= radius; x++) {
        for (int z = -radius; z <= radius; z++) {
            int cx = centerChunkX + x;
            int cz = centerChunkZ + z;
            std::pair<int, int> coord = {cx, cz};

            if (m_chunks.find(coord) == m_chunks.end() && m_generating.find(coord) == m_generating.end()) {
                m_chunks[coord] = std::make_unique<Chunk>(cx, cz, m_seed);
                m_meshQueue.push(coord);
            }
        }
    }
    ProcessQueues(9999.0, 9999.0);
}

void World::UpdateStreaming(int playerChunkX, int playerChunkZ, int loadRadius, int unloadRadius) {
    std::vector<std::pair<int, int>> toUnload;

    for (const auto& [coord, chunk] : m_chunks) {
        int cx = coord.first;
        int cz = coord.second;
        if (std::abs(cx - playerChunkX) > unloadRadius || std::abs(cz - playerChunkZ) > unloadRadius) {
            toUnload.push_back(coord);
        }
    }

    for (const auto& coord : toUnload) {
        m_chunks.erase(coord);
    }

    std::vector<std::pair<int, int>> missingChunks;
    for (int x = -loadRadius; x <= loadRadius; x++) {
        for (int z = -loadRadius; z <= loadRadius; z++) {
            int cx = playerChunkX + x;
            int cz = playerChunkZ + z;
            std::pair<int, int> coord = {cx, cz};

            if (x * x + z * z <= loadRadius * loadRadius) {
                std::lock_guard<std::mutex> genLock(m_generatingMutex);
                if (m_chunks.find(coord) == m_chunks.end() && m_generating.find(coord) == m_generating.end()) {
                    missingChunks.push_back(coord);
                }
            }
        }
    }

    std::sort(missingChunks.begin(), missingChunks.end(), [playerChunkX, playerChunkZ](const auto& a, const auto& b) {
        int distA = (a.first - playerChunkX) * (a.first - playerChunkX) + (a.second - playerChunkZ) * (a.second - playerChunkZ);
        int distB = (b.first - playerChunkX) * (b.first - playerChunkX) + (b.second - playerChunkZ) * (b.second - playerChunkZ);
        return distA < distB;
    });

    if (!missingChunks.empty()) {
        std::lock_guard<std::mutex> genLock(m_generatingMutex);
        std::lock_guard<std::mutex> queueLock(m_genMutex);
        for (const auto& coord : missingChunks) {
            m_generating.insert(coord);
            m_genQueue.push(coord);
        }
        m_cv.notify_all(); // Wake up worker threads
    }
}

void World::ProcessQueues(double maxGenTimeMs, double maxMeshTimeMs) {
    // 1. Drain Completed Chunks from Background Workers (Thread-safe transfer)
    {
        std::lock_guard<std::mutex> lock(m_completedMutex);
        while (!m_completedQueue.empty()) {
            auto chunk = std::move(m_completedQueue.front());
            m_completedQueue.pop();

            std::pair<int, int> coord = {chunk->GetChunkX(), chunk->GetChunkZ()};
            
            {
                std::lock_guard<std::mutex> genLock(m_generatingMutex);
                m_generating.erase(coord);
            }

            // If chunk wasn't unloaded in the meantime, add to loaded map and queue for GPU meshing
            if (m_chunks.find(coord) == m_chunks.end()) {
                m_chunks[coord] = std::move(chunk);
                m_meshQueue.push(coord);
            }
        }
    }

    // 2. Process Mesh Upload Queue (Main thread VBO buffer orphaning within time budget)
    auto meshStart = std::chrono::high_resolution_clock::now();
    while (!m_meshQueue.empty()) {
        auto coord = m_meshQueue.front();
        
        Chunk* chunk = GetChunk(coord.first, coord.second);
        if (!chunk) {
            m_meshQueue.pop();
            continue;
        }

        auto now = std::chrono::high_resolution_clock::now();
        double elapsedMesh = std::chrono::duration<double, std::milli>(now - meshStart).count();
        if (elapsedMesh >= maxMeshTimeMs) {
            break; 
        }

        m_meshQueue.pop();
        chunk->BuildMesh(*this);

        int cx = chunk->GetChunkX();
        int cz = chunk->GetChunkZ();
        if (Chunk* n = GetChunk(cx - 1, cz)) n->BuildMesh(*this);
        if (Chunk* n = GetChunk(cx + 1, cz)) n->BuildMesh(*this);
        if (Chunk* n = GetChunk(cx, cz - 1)) n->BuildMesh(*this);
        if (Chunk* n = GetChunk(cx, cz + 1)) n->BuildMesh(*this);
    }
}

Chunk* World::GetChunk(int cx, int cz) const {
    auto it = m_chunks.find({cx, cz});
    if (it != m_chunks.end()) {
        return it->second.get();
    }
    return nullptr;
}

BlockID World::GetBlock(int x, int y, int z) const {
    if (y < 0 || y >= CHUNK_HEIGHT) return BlockID::AIR;

    int cx, cz, localX, localZ;
    GlobalToLocal(x, y, z, cx, cz, localX, localZ);

    Chunk* chunk = GetChunk(cx, cz);
    if (chunk) {
        return chunk->GetBlock(localX, y, localZ);
    }
    return BlockID::AIR;
}

void World::SetBlock(int x, int y, int z, BlockID id) {
    if (y < 0 || y >= CHUNK_HEIGHT) return;

    int cx, cz, localX, localZ;
    GlobalToLocal(x, y, z, cx, cz, localX, localZ);

    Chunk* chunk = GetChunk(cx, cz);
    if (chunk) {
        chunk->SetBlock(localX, y, localZ, id);
        chunk->BuildMesh(*this);

        if (localX == 0)                { if (Chunk* n = GetChunk(cx - 1, cz)) n->BuildMesh(*this); }
        if (localX == CHUNK_WIDTH - 1)  { if (Chunk* n = GetChunk(cx + 1, cz)) n->BuildMesh(*this); }
        if (localZ == 0)                { if (Chunk* n = GetChunk(cx, cz - 1)) n->BuildMesh(*this); }
        if (localZ == CHUNK_DEPTH - 1)  { if (Chunk* n = GetChunk(cx, cz + 1)) n->BuildMesh(*this); }
    }
}

size_t World::GetTotalQuads() const {
    size_t total = 0;
    for (const auto& [coord, chunk] : m_chunks) {
        total += chunk->GetQuadCount();
    }
    return total;
}