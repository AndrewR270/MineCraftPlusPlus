#include "ParticleSystem.h"
#include "../world/BlockRegistry.h"
#include <glad/glad.h>
#include <algorithm>
#include <ctime>

ParticleSystem::ParticleSystem()
    : m_shader("shaders/particle.vs", "shaders/particle.fs"),
      m_rng(static_cast<unsigned int>(std::time(nullptr)))
{
    // Unit billboard quad centered at (0, 0) with local UVs in [0, 1]
    const float quadVerts[] = {
        -0.5f, -0.5f, 0.0f, 0.0f,
        0.5f, -0.5f, 1.0f, 0.0f,
        0.5f, 0.5f, 1.0f, 1.0f,

        -0.5f, -0.5f, 0.0f, 0.0f,
        0.5f, 0.5f, 1.0f, 1.0f,
        -0.5f, 0.5f, 0.0f, 1.0f};

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

ParticleSystem::~ParticleSystem()
{
    if (m_vbo)
    {
        glDeleteBuffers(1, &m_vbo);
        m_vbo = 0;
    }
    if (m_vao)
    {
        glDeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
}

void ParticleSystem::SpawnBlockBreak(const glm::ivec3 &blockPos, BlockID id, int count)
{
    if (id == BlockID::AIR)
    {
        return;
    }

    const BlockData &data = BlockRegistry::GetInstance().GetBlock(id);
    const UVCoord &tile = data.side; // Side texture usually gives the best visual match

    // Classic biome green tint for grass/leaf crumbs
    glm::vec3 tint(1.0f);
    if (data.hasGrassTint)
    {
        tint = glm::vec3(0.48f, 0.77f, 0.31f);
    }

    std::uniform_real_distribution<float> offsetDist(-0.42f, 0.42f);
    std::uniform_real_distribution<float> velHorizDist(-1.8f, 1.8f);
    std::uniform_real_distribution<float> velUpDist(1.2f, 3.8f);
    std::uniform_real_distribution<float> sizeDist(0.07f, 0.14f);
    std::uniform_real_distribution<float> lifeDist(0.35f, 0.75f);
    std::uniform_real_distribution<float> subUVDist(0.0f, 0.75f); // 25%x25% sub-crop of the tile

    const float tileW = tile.uMax - tile.uMin;
    const float tileH = tile.vMax - tile.vMin;
    const float cropFrac = 0.25f;

    glm::vec3 center = glm::vec3(blockPos);

    for (int i = 0; i < count; i++)
    {
        BreakParticle p;
        p.pos = center + glm::vec3(offsetDist(m_rng), offsetDist(m_rng), offsetDist(m_rng));
        p.vel = glm::vec3(velHorizDist(m_rng), velUpDist(m_rng), velHorizDist(m_rng));

        float subU = subUVDist(m_rng);
        float subV = subUVDist(m_rng);
        p.uvRect = glm::vec4(
            tile.uMin + subU * tileW,
            tile.vMin + subV * tileH,
            tile.uMin + (subU + cropFrac) * tileW,
            tile.vMin + (subV + cropFrac) * tileH);

        p.tint = tint;
        p.size = sizeDist(m_rng);
        p.age = 0.0f;
        p.lifetime = lifeDist(m_rng);

        m_particles.push_back(p);
    }
}

void ParticleSystem::Update(float deltaTime)
{
    const float gravity = 14.0f;
    const float drag = 1.6f;

    for (auto it = m_particles.begin(); it != m_particles.end();)
    {
        it->age += deltaTime;
        if (it->age >= it->lifetime)
        {
            it = m_particles.erase(it);
            continue;
        }

        it->vel.y -= gravity * deltaTime;
        it->vel.x *= std::max(0.0f, 1.0f - drag * deltaTime);
        it->vel.z *= std::max(0.0f, 1.0f - drag * deltaTime);
        it->pos += it->vel * deltaTime;
        ++it;
    }
}

void ParticleSystem::Draw(const glm::mat4 &view, const glm::mat4 &projection, const Texture &atlas)
{
    if (m_particles.empty())
    {
        return;
    }

    GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);

    atlas.Bind(0);
    m_shader.use();
    m_shader.setMat4("view", view);
    m_shader.setMat4("projection", projection);
    m_shader.setInt("uAtlas", 0);

    GLint posLoc = glGetUniformLocation(m_shader.ID, "uWorldPos");
    GLint sizeLoc = glGetUniformLocation(m_shader.ID, "uSize");
    GLint uvLoc = glGetUniformLocation(m_shader.ID, "uUVRect");
    GLint tintLoc = glGetUniformLocation(m_shader.ID, "uTint");
    GLint alphaLoc = glGetUniformLocation(m_shader.ID, "uAlpha");

    glBindVertexArray(m_vao);
    for (const auto &p : m_particles)
    {
        float lifeRatio = p.age / p.lifetime;
        // Fade out gently during the final 30% of the particle's lifetime
        float alpha = (lifeRatio > 0.7f) ? (1.0f - (lifeRatio - 0.7f) / 0.3f) : 1.0f;

        glUniform3f(posLoc, p.pos.x, p.pos.y, p.pos.z);
        glUniform1f(sizeLoc, p.size);
        glUniform4f(uvLoc, p.uvRect.x, p.uvRect.y, p.uvRect.z, p.uvRect.w);
        glUniform3f(tintLoc, p.tint.x, p.tint.y, p.tint.z);
        glUniform1f(alphaLoc, std::clamp(alpha, 0.0f, 1.0f));

        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    glBindVertexArray(0);

    if (cullWasEnabled)
    {
        glEnable(GL_CULL_FACE);
    }
    if (!blendWasEnabled)
    {
        glDisable(GL_BLEND);
    }
}