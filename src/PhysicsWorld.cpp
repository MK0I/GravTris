#include "PhysicsWorld.h"
#include "GameConfig.h"

bool PhysicsWorld::Create()
{
    b2WorldDef def = b2DefaultWorldDef();
    def.gravity = { g_config.physics.gravityX, g_config.physics.gravityY };
    m_world = b2CreateWorld(&def);
    return b2World_IsValid(m_world);

}

void PhysicsWorld::Destroy()
{
    if (b2World_IsValid(m_world))
    {
        b2DestroyWorld(m_world);   // Clean up
        m_world = b2_nullWorldId;

    }

}

void PhysicsWorld::Step(float dt)
{
    b2World_Step(m_world, dt, g_config.physics.subSteps);

}