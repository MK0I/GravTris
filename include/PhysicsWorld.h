#pragma once
#include <box2d/box2d.h>

class PhysicsWorld
{
public:
    bool Create();
    void Destroy();
    void Step(float dt);
    b2WorldId Id() const { return m_world; }

private:
    b2WorldId m_world = b2_nullWorldId;
};

// Single place that knows Box2D's shape-def layout (it changed after 3.0).
// If the compiler rejects 'material', check b2ShapeDef in types.h and edit here only.
inline b2ShapeDef MakeShapeDef(float density, float friction)
{
    b2ShapeDef sd = b2DefaultShapeDef();
    sd.density = density;
    sd.material.friction = friction;   // 3.0 used: sd.friction = friction;
    return sd;
}