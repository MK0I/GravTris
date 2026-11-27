#pragma once
#include "Tetromino.h"
#include "GameConfig.h"
#include <vector>
#include <random>
#include <algorithm>

// Debris Particle Struct
struct DebrisParticle
{
    float x, y, vx, vy, rot, vrot, size, life, maxLife;
    TetColor color;

};

class DebrisSystem
{
    public:
        void Burst(b2Vec2 cellPos, b2Vec2 pieceCenter, TetColor color)
        {
            std::uniform_real_distribution<float> u(-1.0f, 1.0f);
            std::uniform_real_distribution<float> u01(0.0f, 1.0f);
            const b2Vec2 out{ cellPos.x - pieceCenter.x, cellPos.y - pieceCenter.y };

            for (int i = 0; i < 4; ++i)
            {
                DebrisParticle p;
                p.x = cellPos.x + u(m_rng) * 0.3f;
                p.y = cellPos.y + u(m_rng) * 0.3f;
                p.vx = out.x * 3.0f + u(m_rng) * 2.5f;
                p.vy = out.y * 3.0f + u(m_rng) * 2.5f + 1.5f;
                p.rot = u(m_rng) * 3.14f;
                p.vrot = u(m_rng) * 8.0f;
                p.size = 0.08f + 0.12f * u01(m_rng);
                p.maxLife = p.life = 0.6f + 0.5f * u01(m_rng);
                p.color = color;
                m_particles.push_back(p);

            }

        }

        void Update(float dt)
        {
            for (auto& p : m_particles)
            {
                p.vy += g_config.physics.gravityY * dt;
                p.x += p.vx * dt;
                p.y += p.vy * dt;
                p.rot += p.vrot * dt;
                p.life -= dt;
            }

            m_particles.erase(std::remove_if(m_particles.begin(), m_particles.end(),
                [](const DebrisParticle& p) { return p.life <= 0.0f; }), m_particles.end());
        }

        void Clear() { m_particles.clear(); }

        const std::vector<DebrisParticle>& All() const { return m_particles; }

    private:
        std::vector<DebrisParticle> m_particles;
        std::mt19937 m_rng{ std::random_device{}() };

};