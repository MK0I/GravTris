#pragma once
#include "Tetromino.h"
#include "Debris.h"
#include <vector>
#include <random>

enum class ImpulseDir { Left, Down, Right };

struct ScoreState
{
    int score = 0;
    int linesCleared = 0;
};

class TetrominoManager
{
public:
    void Init(b2WorldId world);

    // RNG Piece Spawning. Returns false (and spawns nothing) if the spawn zone is blocked.
    bool SpawnRandom();
    void Spawn(TetrominoType type);

    // Resets Game State (clears all pieces, resets ids, timers and debris)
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
    // Speed clamp + out-of-bounds kill zone. Returns true if the controlled piece was removed.
    bool EnforceLimits();
    // Dynamic to Static Conversion
    void PieceSetting(float dt);
    // Row clearing from Settled pieces. Returns the number of bands cleared this step.
    int UpdateClearing();
    // Overflow Detection Bool
    bool UpdateOverflow(float dt);

    const ScoreState& Score() const { return m_score; }
    TetrominoType NextType() const { return m_nextType; }
    // Settled-cell coverage (0..1) of each band, band k starting at y = k * clear.bandStep. For the debug gauge.
    const std::vector<float>& BandCoverage() const { return m_bandCoverage; }

    // DEBUG ONLY (remove later): fills one row of Settled monominoes, optionally leaving a gap column.
    void DebugFillRow(int row, int gapCol);

    DebrisSystem& Debris() { return m_debris; }

private:
    // True if a resting piece occupies the spawn zone.
    bool SpawnBlocked() const;
    // Weighted random type from g_config.spawn.weight.
    TetrominoType RollType();
    // Creates the dynamic body and one box shape per cell for t (t.id, t.cells, t.cellCount must be set).
    void CreateBody(Tetromino& t, b2Vec2 pos, b2Rot rot);

    b2WorldId  m_world = b2_nullWorldId;
    std::vector<Tetromino> m_pieces;   // Piece Index
    int        m_currentIndex = -1;
    int        m_nextId = 1;
    float      m_overflowTimer = 0.0f;
    ScoreState m_score;
    std::vector<float> m_bandCoverage;
    TetrominoType m_nextType = TetrominoType::T;   // the preview piece; SpawnRandom consumes it
    DebrisSystem m_debris;
    std::mt19937 m_rng{ std::random_device{}() };

};