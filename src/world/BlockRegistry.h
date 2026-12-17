#ifndef BLOCK_REGISTRY_H
#define BLOCK_REGISTRY_H

#include "Block.h"
#include <unordered_map>

class BlockRegistry
{
private:
    std::unordered_map<BlockID, BlockData> blocks;
    std::unordered_map<BlockID, float> breakTimes;
    BlockRegistry();

public:
    static BlockRegistry &GetInstance();
    const BlockData &GetBlock(BlockID id) const;

    // Returns base hand-mining duration in seconds, or -1.0f if unbreakable/non-mineable.
    float GetBreakTime(BlockID id) const;
    void SetBreakTime(BlockID id, float seconds);
};

#endif