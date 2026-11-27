#pragma once
#include <box2d/box2d.h>
#include <array>

enum class TetrominoType { I, O, T, S, Z, J, L, Count };

enum class TetrominoState { Spawned, Active, Falling, Settling, Settled, Shattering, Removed };

struct TetColor { float r, g, b; };

struct Tetromino
{
    int            id = 0;
    TetrominoType  type = TetrominoType::T;
    TetrominoState state = TetrominoState::Spawned;
    TetColor       color{ 1, 1, 1 };
    std::array<b2Vec2, 4> cells{};          // local cell centers, relative to body origin (centroid)
    b2BodyId       body = b2_nullBodyId;
    bool           impulseAvailable = true; // shared A/S/D allowance

    // M3
    bool           hasContact = false;      // first contact made (floor or another piece)
    float          contactTimer = 0.0f;     // time since first contact
    float          age = 0.0f;              // time since spawn while controlled
    float          settleTimer = 0.0f;      // time spent calm and touching
};

// Local cell centers (1 cell = 1 m), recentered so the origin is the piece centroid.
std::array<b2Vec2, 4> GetLocalCells(TetrominoType type);
TetColor              GetTetrominoColor(TetrominoType type);