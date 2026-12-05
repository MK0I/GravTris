#pragma once
#include <box2d/box2d.h>
#include <array>

// First 7 are the classic tetrominoes, the rest are the extra shapes.
// Order must match GameConfig shatter.speed[] and spawn.weight[] (16 entries).
enum class TetrominoType
{
    I, O, T, S, Z, J, L,
    Monomino, Domino, Tromino, VTromino, U, X, P, Q, TPentomino,
    Count
};

enum class TetrominoState { Spawned, Active, Falling, Settling, Settled, Shattering, Removed };

struct TetColor { float r, g, b; };

constexpr int kMaxCells = 5;
using CellArray = std::array<b2Vec2, kMaxCells>;

struct Tetromino
{
    int            id = 0;
    TetrominoType  type = TetrominoType::T;
    TetrominoState state = TetrominoState::Spawned;
    TetColor       color{ 1, 1, 1 };
    CellArray      cells{};                 // Cell Center Coordinates (first cellCount are valid)
    int            cellCount = 4;
    std::array<b2ShapeId, kMaxCells> shapes{};  // One shape handle per cell (for cell-level clearing later)
    b2BodyId       body = b2_nullBodyId;
    bool           impulseAvailable = true; // Control Allowance

    bool           hasContact = false;      // Contact Flag
    float          contactTimer = 0.0f;     // Time to Contact
    float          age = 0.0f;              // Piece Lifespan
    float          settleTimer = 0.0f;      // Settlement
    bool           slamImmune = false;      // Set by the down impulse; no shatter until the piece settles

};

// Local cell centers (1 cell = 1 m), recentered so the origin is the piece centroid.
// Only the first GetCellCount(type) entries are valid.
CellArray   GetLocalCells(TetrominoType type);
int         GetCellCount(TetrominoType type);
TetColor    GetTetrominoColor(TetrominoType type);
const char* GetTetrominoName(TetrominoType type);