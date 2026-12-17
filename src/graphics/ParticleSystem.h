#ifndef PARTICLE_SYSTEM_H
#define PARTICLE_SYSTEM_H

#include <glm.hpp>
#include <vector>
#include <random>
#include "../world/Block.h"
#include "Shader.h"
#include "Texture.h"

struct BreakParticle
{
    glm::vec3 pos{0.0f};
    glm::vec3 vel{0.0f};
    glm::vec4 uvRect{0.0f, 0.0f, 1.0f, 1.0f}; // uMin, vMin, uMax, vMax
    glm::vec3 tint{1.0f};
    float size = 0.1f;
    float age = 0.0f;
    float lifetime = 0.6f;
};

// Spawns and renders billboarded block-fragment "crumb" particles when blocks break.
class ParticleSystem
{
public:
    ParticleSystem();
    ~ParticleSystem();

    ParticleSystem(const ParticleSystem &) = delete;
    ParticleSystem &operator=(const ParticleSystem &) = delete;

    // Emits a burst of textured crumb particles sampled from the broken block's atlas tile.
    void SpawnBlockBreak(const glm::ivec3 &blockPos, BlockID id, int count = 24);

    // Advances particle physics (velocity, gravity, drag, lifetime expiration).
    void Update(float deltaTime);

    // Draws all live particles as camera-facing quads textured from the terrain atlas.
    void Draw(const glm::mat4 &view, const glm::mat4 &projection, const Texture &atlas);

private:
    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    Shader m_shader;
    std::vector<BreakParticle> m_particles;
    std::mt19937 m_rng;
};

#endif