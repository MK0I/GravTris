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

    // RNG Piece Spawning
    void SpawnRandom();
    void Spawn(TetrominoType type);

    // Resets Game State (clears all pieces, resets RNG, 
    void Reset();

    Tetromino* Current();
    const std::vector<Tetromino>& All() const { return m_pieces; }

    // Piece Rotation
    void ApplyTorque(float dir);
    // Clamp Rotation Speed
    void ClampAngularVelocity();
    // Impulse Limiter
    bool TryApplyImpulse(ImpulseDir dir);

    // FixedUpdate Funcs
    // Control Release | Piece Spawning | Contact Events Reader
    bool Conversion(float dt);
    // Shatter Mechanics
    bool Shatter();
    // Dynamic to Static Conversion
    void PieceSetting(float dt);
    // Overflow Detection Bool
    bool UpdateOverflow(float dt);

    DebrisSystem& Debris() { return m_debris; }

private:
    b2WorldId  m_world = b2_nullWorldId;
    std::vector<Tetromino> m_pieces;   // Piece Index
    int        m_currentIndex = -1;
    int        m_nextId = 1;
    float      m_overflowTimer = 0.0f;
    DebrisSystem m_debris;
    std::mt19937 m_rng{ std::random_device{}() };

};