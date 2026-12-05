#include "Playfield.h"
#include "GameConfig.h"
#include "PhysicsWorld.h"

void Playfield::AddStaticBox(b2WorldId world, float cx, float cy, float hx, float hy, bool visible)
{
    b2BodyDef bd = b2DefaultBodyDef();
    bd.type = b2_staticBody;
    bd.position = { cx, cy };
    b2BodyId body = b2CreateBody(world, &bd);

    b2ShapeDef sd = MakeShapeDef(0.0f, 0.6f);
    b2Polygon box = b2MakeBox(hx, hy);
    b2CreatePolygonShape(body, &sd, &box);

    if (visible)
    {
        m_rects.push_back({ cx, cy, hx, hy });   // only visible boxes are drawn

    }

}

void Playfield::Create(b2WorldId world)
{
    const auto& p = g_config.playfield;
    const float t = p.wallThickness * 0.5f;
    const float hw = p.width * 0.5f;
    const float hh = p.height * 0.5f;

    AddStaticBox(world, hw, -t, hw + p.wallThickness, t);              // Game Floor
    AddStaticBox(world, -t, hh, t, hh + p.wallThickness);              // Left Game Wall
    AddStaticBox(world, p.width + t, hh, t, hh + p.wallThickness);     // Right Game Wall

    // Invisible lid: null user data, so the handoff test (tag 0, y >= 0) treats it as a wall.
    AddStaticBox(world, hw, p.ceilingY, hw + p.wallThickness, t, false);

}
