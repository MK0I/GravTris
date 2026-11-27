#pragma once
#include "Tetromino.h"
#include "Debris.h"
#include <vector>
#include <random>

enum class ImpulseDir { Left, Down, Right };

class TetrominoManager
{
public:
    void Init(b2WorldId world);

    // Spawns a random piece, makes it the controlled piece.
    void SpawnRandom();
    void Spawn(TetrominoType type);

    // Destroys every piece and debris, resets ids and timers (used by the R restart key).
    // Does not touch the world or the playfield walls.
    void Reset();

    Tetromino* Current();
    const std::vector<Tetromino>& All() const { return m_pieces; }

    // dir: +1 = counterclockwise (Q), -1 = clockwise (E). Call once per physics step.
    void ApplyTorque(float dir);
    // Clamp angular velocity (call after each physics step).
    void ClampAngularVelocity();
    // Consumes the shared allowance. Returns true if applied.
    bool TryApplyImpulse(ImpulseDir dir);

    // ---- Per-physics-step updates, call in this order after b2World_Step ----
    // True = control released, spawn the next piece. Reads contact events.
    bool Conversion(float dt);
    // True = the controlled piece was destroyed. Reads hit events, may destroy bodies.
    bool Shatter();
    // Freezes calm, touching pieces into static bodies.
    void PieceSetting(float dt);
    // True = game over.
    bool UpdateOverflow(float dt);

    DebrisSystem& Debris() { return m_debris; }

private:
    b2WorldId  m_world = b2_nullWorldId;
    std::vector<Tetromino> m_pieces;   // never erased: id - 1 is the index
    int        m_currentIndex = -1;
    int        m_nextId = 1;
    float      m_overflowTimer = 0.0f;
    DebrisSystem m_debris;
    std::mt19937 m_rng{ std::random_device{}() };
};