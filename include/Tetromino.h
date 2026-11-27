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
    std::array<b2Vec2, 4> cells{};          // Cell Center Coordinates
    b2BodyId       body = b2_nullBodyId;
    bool           impulseAvailable = true; // Control Allowance

    bool           hasContact = false;      // Contact Flag
    float          contactTimer = 0.0f;     // Time to Contact
    float          age = 0.0f;              // Piece Lifespan
	float          settleTimer = 0.0f;      // Settlement

};

// Local cell centers (1 cell = 1 m), recentered so the origin is the piece centroid.
std::array<b2Vec2, 4> GetLocalCells(TetrominoType type);
TetColor              GetTetrominoColor(TetrominoType type);