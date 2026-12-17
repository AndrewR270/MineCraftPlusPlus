#ifndef BLOCK_BREAKER_H
#define BLOCK_BREAKER_H

#include <glm.hpp>
#include "Block.h"

// Tracks hold-to-break progress for a targeted block in Survival mode.
class BlockBreaker
{
public:
    BlockBreaker() = default;

    // Resets active mining state (e.g., when releasing left-click, changing targets, or leaving PLAYING).
    void Reset();

    // Advances mining progress for the currently targeted block.
    // Returns true on the exact tick when progress reaches 1.0f (block should break).
    bool Update(bool hasTarget,
                const glm::ivec3 &targetPos,
                BlockID targetBlock,
                float deltaTime,
                float speedMultiplier = 1.0f);

    bool IsBreaking() const { return m_active; }
    glm::ivec3 GetTargetPos() const { return m_targetPos; }
    float GetProgress() const { return m_progress; }

    // Maps [0.0, 1.0) progress into a 0..9 crack stage index for row 15, cols 0..9 in textures.png.
    int GetCrackStage() const;

private:
    bool m_active = false;
    glm::ivec3 m_targetPos{0};
    BlockID m_targetBlock = BlockID::AIR;
    float m_elapsed = 0.0f;
    float m_requiredTime = 0.0f;
    float m_progress = 0.0f;
};

#endif