#include "Tetromino.h"

namespace
{
    struct IVec { int x, y; };

    struct Layout
    {
        int  count;
        IVec c[kMaxCells];
    };

    // Grid layouts (y up). GetLocalCells recenters on the mean, so any cell count works.
    const Layout kLayouts[(int)TetrominoType::Count] =
    {
        /* I        */{ 4,{ { 0,0 },{ 1,0 },{ 2,0 },{ 3,0 } } },
        /* O        */{ 4,{ { 0,0 },{ 1,0 },{ 0,1 },{ 1,1 } } },
        /* T        */{ 4,{ { 0,0 },{ 1,0 },{ 2,0 },{ 1,1 } } },
        /* S        */{ 4,{ { 0,0 },{ 1,0 },{ 1,1 },{ 2,1 } } },
        /* Z        */{ 4,{ { 1,0 },{ 2,0 },{ 0,1 },{ 1,1 } } },
        /* J        */{ 4,{ { 0,0 },{ 1,0 },{ 2,0 },{ 0,1 } } },
        /* L        */{ 4,{ { 0,0 },{ 1,0 },{ 2,0 },{ 2,1 } } },
        /* Monomino */{ 1,{ { 0,0 } } },
        /* Domino   */{ 2,{ { 0,0 },{ 1,0 } } },
        /* Tromino  */{ 3,{ { 0,0 },{ 1,0 },{ 2,0 } } },
        /* V-Trom.  */{ 3,{ { 0,0 },{ 1,0 },{ 0,1 } } },
        /* U        */{ 5,{ { 0,0 },{ 1,0 },{ 2,0 },{ 0,1 },{ 2,1 } } },
        /* X        */{ 5,{ { 1,0 },{ 0,1 },{ 1,1 },{ 2,1 },{ 1,2 } } },
        /* P        */{ 5,{ { 0,0 },{ 1,0 },{ 0,1 },{ 1,1 },{ 0,2 } } },
        /* Q (P mirrored) */{ 5,{ { 0,0 },{ 1,0 },{ 0,1 },{ 1,1 },{ 1,2 } } },
        /* T-Pent.  */{ 5,{ { 0,2 },{ 1,2 },{ 2,2 },{ 1,1 },{ 1,0 } } },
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
        { 0.95f, 0.95f, 0.95f },  // Monomino
        { 0.95f, 0.60f, 0.70f },  // Domino
        { 0.55f, 0.90f, 0.85f },  // Tromino
        { 0.70f, 0.85f, 0.30f },  // V-Tromino
        { 0.60f, 0.45f, 0.30f },  // U
        { 0.85f, 0.40f, 0.60f },  // X
        { 0.45f, 0.65f, 0.95f },  // P
        { 0.95f, 0.75f, 0.40f },  // Q
        { 0.55f, 0.35f, 0.65f },  // T-Pentomino
    };

    const char* kNames[(int)TetrominoType::Count] =
    {
        "I", "O", "T", "S", "Z", "J", "L",
        "Monomino", "Domino", "Tromino", "V-Tromino", "U", "X", "P", "Q", "T-Pentomino"
    };
}

int GetCellCount(TetrominoType type)
{
    return kLayouts[(int)type].count;

}

CellArray GetLocalCells(TetrominoType type)
{
    const Layout& l = kLayouts[(int)type];

    // Center Point Calculation
    float mx = 0.0f, my = 0.0f;
    for (int i = 0; i < l.count; ++i)
    {
        mx += (float)l.c[i].x; my += (float)l.c[i].y;
    }

    mx /= (float)l.count; my /= (float)l.count;

    CellArray out{};
    for (int i = 0; i < l.count; ++i)
    {
        out[i] = { (float)l.c[i].x - mx, (float)l.c[i].y - my };
    }

    return out;

}

TetColor GetTetrominoColor(TetrominoType type)
{
    return kColors[(int)type];

}

const char* GetTetrominoName(TetrominoType type)
{
    return kNames[(int)type];

}