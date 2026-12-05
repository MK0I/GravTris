#pragma once
#include <box2d/box2d.h>
#include <vector>

struct PlayfieldRect
{
    float cx, cy, hx, hy;   // Center and half-extents (world meters)
};

// Static floor, walls and an invisible top wall. Interior spans x:[0,width], y:[0,height].
class Playfield
{
    public:
        void Create(b2WorldId world);
        const std::vector<PlayfieldRect>& Boundaries() const { return m_rects; }

    private:
        void AddStaticBox(b2WorldId world, float cx, float cy, float hx, float hy, bool visible = true);
        std::vector<PlayfieldRect> m_rects;
};
