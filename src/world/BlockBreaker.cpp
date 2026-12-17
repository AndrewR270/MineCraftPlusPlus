#include "BlockBreaker.h"
#include "BlockRegistry.h"
#include <algorithm>
#include <cmath>

void BlockBreaker::Reset()
{
    m_active = false;
    m_targetPos = glm::ivec3(0);
    m_targetBlock = BlockID::AIR;
    m_elapsed = 0.0f;
    m_requiredTime = 0.0f;
    m_progress = 0.0f;
}

bool BlockBreaker::Update(bool hasTarget,
                          const glm::ivec3 &targetPos,
                          BlockID targetBlock,
                          float deltaTime,
                          float speedMultiplier)
{
    if (!hasTarget || targetBlock == BlockID::AIR)
    {
        Reset();
        return false;
    }

    float baseTime = BlockRegistry::GetInstance().GetBreakTime(targetBlock);

    // Negative breakTime denotes unbreakable/non-mineable blocks (such as Bedrock, Water, Lava).
    if (baseTime < 0.0f)
    {
        Reset();
        return false;
    }

    // Restart progress if the player shifts aim to a different block or block type changes.
    if (!m_active || m_targetPos != targetPos || m_targetBlock != targetBlock)
    {
        m_active = true;
        m_targetPos = targetPos;
        m_targetBlock = targetBlock;
        m_elapsed = 0.0f;
        m_progress = 0.0f;
    }

    float effectiveMultiplier = std::max(0.05f, speedMultiplier);
    m_requiredTime = baseTime / effectiveMultiplier;

    // Instant break if required time is near zero.
    if (m_requiredTime <= 0.001f)
    {
        m_progress = 1.0f;
        Reset();
        return true;
    }

    m_elapsed += std::max(0.0f, deltaTime);
    m_progress = std::clamp(m_elapsed / m_requiredTime, 0.0f, 1.0f);

    if (m_elapsed >= m_requiredTime)
    {
        Reset();
        return true;
    }

    return false;
}

int BlockBreaker::GetCrackStage() const
{
    if (!m_active || m_progress <= 0.0f)
    {
        return 0;
    }
    int stage = static_cast<int>(std::floor(m_progress * 10.0f));
    return std::clamp(stage, 0, 9);
}