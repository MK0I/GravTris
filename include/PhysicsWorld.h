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

// Shape Def Helper (For Compiler Errors)
inline b2ShapeDef MakeShapeDef(float density, float friction)
{
    b2ShapeDef sd = b2DefaultShapeDef();
    sd.density = density;
    sd.material.friction = friction;   // Box2D 3.0 used: sd.friction = friction
    return sd;
}