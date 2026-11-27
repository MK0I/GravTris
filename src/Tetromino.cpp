#include "Tetromino.h"

namespace
{
    struct IVec { int x, y; };

    // Grid layouts aka Tetromino Vertices; Origin is the center point all 4 cells
    const IVec kLayouts[(int)TetrominoType::Count][4] =
    {
        /* I */{ { 0,0 },{ 1,0 },{ 2,0 },{ 3,0 } },
        /* O */{ { 0,0 },{ 1,0 },{ 0,1 },{ 1,1 } },
        /* T */{ { 0,0 },{ 1,0 },{ 2,0 },{ 1,1 } },
        /* S */{ { 0,0 },{ 1,0 },{ 1,1 },{ 2,1 } },
        /* Z */{ { 1,0 },{ 2,0 },{ 0,1 },{ 1,1 } },
        /* J */{ { 0,0 },{ 1,0 },{ 2,0 },{ 0,1 } },
        /* L */{ { 0,0 },{ 1,0 },{ 2,0 },{ 2,1 } },
    };

    const TetColor kColors[(int)TetrominoType::Count] =
    {
        { 0.00f, 0.80f, 0.85f },  // I
        { 0.95f, 0.85f, 0.15f },  // O
        { 0.65f, 0.30f, 0.80f },  // T
        { 0.30f, 0.80f, 0.35f },  // S
        { 0.90f, 0.25f, 0.25f },  // Z
        { 0.25f, 0.40f, 0.90f },  // J
        { 0.95f, 0.55f, 0.15f },  // L
    };
}

std::array<b2Vec2, 4> GetLocalCells(TetrominoType type)
{
    const IVec* l = kLayouts[(int)type];

    // Center Point Calculation
    float mx = 0.0f, my = 0.0f;
    for (int i = 0; i < 4; ++i)
    {
        mx += (float)l[i].x; my += (float)l[i].y;
    }

    mx *= 0.25f; my *= 0.25f;

    std::array<b2Vec2, 4> out{};
    for (int i = 0; i < 4; ++i)
    {
        out[i] = { (float)l[i].x - mx, (float)l[i].y - my };
    }
        
    return out;

}

TetColor GetTetrominoColor(TetrominoType type)
{
    return kColors[(int)type];

}