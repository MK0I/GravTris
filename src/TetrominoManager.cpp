#include "TetrominoManager.h"
#include "GameConfig.h"
#include "PhysicsWorld.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <unordered_map>

// World-space centers of a piece's four cells.
static void WorldCells(const Tetromino& t, b2Vec2 out[4])
{
    const b2Vec2 pos = b2Body_GetPosition(t.body);
    const float a = b2Rot_GetAngle(b2Body_GetRotation(t.body));
    const float cs = std::cos(a), sn = std::sin(a);

    for (int i = 0; i < 4; ++i)
    {
        out[i] = { pos.x + t.cells[i].x * cs - t.cells[i].y * sn,
                           pos.y + t.cells[i].x * sn + t.cells[i].y * cs };

    }
        
}

void TetrominoManager::Init(b2WorldId world)
{
    m_world = world;

}

void TetrominoManager::Reset()
{
    for (Tetromino& t : m_pieces)
    {
        if (b2Body_IsValid(t.body))
        {
            b2DestroyBody(t.body);

        }

    }
        
    m_pieces.clear();
    m_currentIndex = -1;
    m_nextId = 1;
    m_overflowTimer = 0.0f;
    m_debris.Clear();

}

void TetrominoManager::SpawnRandom()
{
    std::uniform_int_distribution<int> d(0, (int)TetrominoType::Count - 1);
    Spawn((TetrominoType)d(m_rng));

}

void TetrominoManager::Spawn(TetrominoType type)
{
    // Control Release from Previous Piece
    if (Tetromino* prev = Current())
    {
        prev->state = TetrominoState::Falling;

    }
        
    const auto& c = g_config.control;
    const auto& p = g_config.playfield;

    Tetromino t;
    t.id = m_nextId++;
    t.type = type;
    t.cells = GetLocalCells(type);
    t.color = GetTetrominoColor(type);
    t.state = TetrominoState::Active;
    t.impulseAvailable = true;

    b2BodyDef bd = b2DefaultBodyDef();
    bd.type = b2_dynamicBody;
    bd.position = { p.spawnX, p.spawnY };
    bd.angularDamping = c.angularDamping;
    bd.linearDamping = c.linearDamping;
    bd.userData = (void*)(uintptr_t)t.id;     // ID, never a raw pointer
    t.body = b2CreateBody(m_world, &bd);

    b2ShapeDef sd = MakeShapeDef(1.0f, 0.6f);
    sd.enableHitEvents = true;       // off by default in Box2D 3.x
    sd.enableContactEvents = true;   // needed by UpdateHandoff
    for (const b2Vec2& cell : t.cells)
    {
        b2Polygon box = b2MakeOffsetBox(0.5f, 0.5f, cell, b2MakeRot(0.0f));
        b2CreatePolygonShape(t.body, &sd, &box);

    }

    m_pieces.push_back(t);
    m_currentIndex = (int)m_pieces.size() - 1;

    static const char* kNames[] = { "I", "O", "T", "S", "Z", "J", "L" };
    std::printf("Spawned piece %d (%s), impulse ready\n", t.id, kNames[(int)type]);

}

Tetromino* TetrominoManager::Current()
{
    if (m_currentIndex < 0 || m_currentIndex >= (int)m_pieces.size())
    {
        return nullptr;
    }

    Tetromino& t = m_pieces[m_currentIndex];
    return b2Body_IsValid(t.body) ? &t : nullptr;

}

void TetrominoManager::ApplyTorque(float dir)
{
    Tetromino* t = Current();
    if (!t || dir == 0.0f)
    {
        return;

    }

    // Rotational Inertia Scaling for same Angular Acceleration
    const float inertia = b2Body_GetRotationalInertia(t->body);
    b2Body_ApplyTorque(t->body, dir * g_config.control.torqueAccel * inertia, true);

}

void TetrominoManager::ClampAngularVelocity()
{
    Tetromino* t = Current();
    if (!t)
    {
        return;

    }

    const float maxW = g_config.control.maxAngularVelocity;
    const float w = b2Body_GetAngularVelocity(t->body);
    const float clamped = std::clamp(w, -maxW, maxW);

    if (clamped != w)
    {
        b2Body_SetAngularVelocity(t->body, clamped);

    }

}

bool TetrominoManager::TryApplyImpulse(ImpulseDir dir)
{
    Tetromino* t = Current();
    if (!t || !t->impulseAvailable)
    {
        return false;

    }

    b2Vec2 d{ 0, 0 };

    switch (dir)
    {
        case ImpulseDir::Left:
            d = { -1,  0 };
            break;
        case ImpulseDir::Right:
            d = { 1,  0 };
            break;
        case ImpulseDir::Down:
            d = { 0, -1 };
            break;

    }

    // Impulse Calculation
    const float mass = b2Body_GetMass(t->body);
    const float k = g_config.control.impulseDeltaV * mass;
    b2Body_ApplyLinearImpulseToCenter(t->body, { d.x * k, d.y * k }, true);

    t->impulseAvailable = false;
    return true;

}

// Dynamic to Static Body Conversion
bool TetrominoManager::Conversion(float dt)
{
    Tetromino* cur = Current();

    if (!cur || cur->state != TetrominoState::Active)
    {
        return false;

    }

    const auto& c = g_config.control;
    cur->age += dt;

    if (!cur->hasContact)
    {
        b2ContactEvents ev = b2World_GetContactEvents(m_world);

        for (int i = 0; i < ev.beginCount; ++i)
        {
            b2BodyId a = b2Shape_GetBody(ev.beginEvents[i].shapeIdA);
            b2BodyId b = b2Shape_GetBody(ev.beginEvents[i].shapeIdB);
            const bool aCur = B2_ID_EQUALS(a, cur->body);
            const bool bCur = B2_ID_EQUALS(b, cur->body);
            if (!aCur && !bCur) continue;

            b2BodyId other = aCur ? b : a;
            const int tag = (int)(uintptr_t)b2Body_GetUserData(other);

            // tag 0 = playfield boundary (null user data). The floor's center is below y = 0,
            // the walls' centers are above it. Wall contact doesn't count.
            if (tag == 0 && b2Body_GetPosition(other).y >= 0.0f)
            {
                continue;

            }
            cur->hasContact = true;
            break;

        }
    }
    else
    {
        cur->contactTimer += dt;

    }

    const bool release = (cur->hasContact && cur->contactTimer >= c.handoffDelay)
        || cur->age >= c.handoffTimeout;
    if (release)
    {
        cur->state = TetrominoState::Falling;

    }

    return release;

}

// Shattering Mechanics
bool TetrominoManager::Shatter()
{
    const auto& s = g_config.shatter;
    b2ContactEvents ev = b2World_GetContactEvents(m_world);

    // Threshold Calculation
    std::unordered_map<int, float> maxSpeed;
    for (int i = 0; i < ev.hitCount; ++i)
    {
        const b2ContactHitEvent& h = ev.hitEvents[i];
        for (b2ShapeId sid : { h.shapeIdA, h.shapeIdB })
        {
            const int id = (int)(uintptr_t)b2Body_GetUserData(b2Shape_GetBody(sid));

			if (id <= 0) // Playfield boundary
            {
                continue;               

            }

            float& m = maxSpeed[id];
            m = std::max(m, h.approachSpeed);

        }

    }

    // RNG Engine
    std::vector<int> doomed;
    std::uniform_real_distribution<float> d01(0.0f, 1.0f);
    for (const auto& [id, speed] : maxSpeed)
    {
        if (id > (int)m_pieces.size())
        {
            continue;

        }
        const Tetromino& t = m_pieces[id - 1];

        if (t.state == TetrominoState::Removed || t.state == TetrominoState::Shattering)
        {
            continue;

        }
        if (speed < s.speed[(int)t.type])
        {
            continue;

        }
        if (d01(m_rng) < s.chance)
        {
            doomed.push_back(id);

        }

    }

    // 3) Deferred destruction: nothing above touched a body.
    bool lostControl = false;
    for (int id : doomed)
    {
        Tetromino& t = m_pieces[id - 1];
        if (!b2Body_IsValid(t.body))
        {
            continue;

        }

        b2Vec2 wc[4];
        WorldCells(t, wc);
        const b2Vec2 center = b2Body_GetPosition(t.body);

        for (int i = 0; i < 4; ++i)
        {
            m_debris.Burst(wc[i], center, t.color);

        }
            
        // Geometric Checker for Static Bodies as SBs do not have inherent triggers
        const float r2 = s.neighborRange * s.neighborRange;
        for (Tetromino& n : m_pieces)
        {
            if (n.id == t.id || n.state != TetrominoState::Settled || !b2Body_IsValid(n.body))
            {
                continue;

            }

            b2Vec2 nc[4];
            WorldCells(n, nc);
            bool near = false;
            for (int i = 0; i < 4 && !near; ++i)
            {
                for (int j = 0; j < 4 && !near; ++j)
                {
                    const float dx = wc[i].x - nc[j].x, dy = wc[i].y - nc[j].y;
                    near = (dx * dx + dy * dy) < r2;

                }

            }

            if (!near)
            {
                continue;

            }

            b2Body_SetType(n.body, b2_dynamicBody);
            b2Body_SetAwake(n.body, true);
            n.state = TetrominoState::Falling;
            n.settleTimer = 0.0f;

        }

        if (&t == Current())
        {
            lostControl = true;

        }

        std::printf("Piece %d shattered\n", t.id);
        b2DestroyBody(t.body);
        t.body = b2_nullBodyId;
        t.state = TetrominoState::Removed;

    }

    return lostControl;

}

// Piece Settlement
void TetrominoManager::PieceSetting(float dt)
{
    const auto& c = g_config.control;

    for (Tetromino& t : m_pieces)
    {
        if (t.state != TetrominoState::Falling && t.state != TetrominoState::Settling)
        {
            continue;

        }

        if (!b2Body_IsValid(t.body))
        {
            continue;

        }

        const b2Vec2 v = b2Body_GetLinearVelocity(t.body);
        const float  w = b2Body_GetAngularVelocity(t.body);
        const bool slow = (v.x * v.x + v.y * v.y) < c.settleLinearSpeed * c.settleLinearSpeed
            && std::fabs(w) < c.settleAngularSpeed;

        b2ContactData data[8];
        const bool touching = b2Body_GetContactData(t.body, data, 8) > 0;

        if (slow && touching)
        {
            t.state = TetrominoState::Settling;
            t.settleTimer += dt;
            
            if (t.settleTimer >= c.settleTime)
            {
                b2Body_SetType(t.body, b2_staticBody);
                t.state = TetrominoState::Settled;

            }

        }
        else
        {
            t.state = TetrominoState::Falling;
            t.settleTimer = 0.0f;

        }

    }

}

// Overflow Detection
bool TetrominoManager::UpdateOverflow(float dt)
{
    const auto& r = g_config.rules;

    // Resting Piece Checker; Ignores active/falling pieces
    bool over = false;
    for (const Tetromino& t : m_pieces)
    {
        if (t.state != TetrominoState::Settled && t.state != TetrominoState::Settling)
        {
            continue;
        }

        if (!b2Body_IsValid(t.body))
        {
            continue;
        }

        b2Vec2 wc[4];
        WorldCells(t, wc);
        for (int i = 0; i < 4; ++i)
        {
            if (wc[i].y + 0.5f > r.overflowY)
            {
                over = true;
                break;

            }

        }
            
        if (over)
        {
            break;

        }

    }

    if (!over)
    {
        if (m_overflowTimer > 0.0f)
        {
            std::printf("Stack dropped back below the line.\n");

        }

        m_overflowTimer = 0.0f;
        return false;

    }

    if (m_overflowTimer == 0.0f)
    {
        std::printf("WARNING: stack above the line, game over in %.1f s\n", r.gameOverDelay);
    }
        

    m_overflowTimer += dt;
    return m_overflowTimer >= r.gameOverDelay;

}