#include "TetrominoManager.h"
#include "GameConfig.h"
#include "PhysicsWorld.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <unordered_map>

// Config arrays must have one entry per piece type.
static_assert(sizeof(GameConfig::ShatterCfg::speed) / sizeof(float) == (size_t)TetrominoType::Count,
    "g_config.shatter.speed must have one entry per TetrominoType");
static_assert(sizeof(GameConfig::SpawnCfg::weight) / sizeof(float) == (size_t)TetrominoType::Count,
    "g_config.spawn.weight must have one entry per TetrominoType");

// World-space centers of a piece's cells (first t.cellCount entries of out are filled).
static void WorldCells(const Tetromino& t, b2Vec2 out[kMaxCells])
{
    const b2Vec2 pos = b2Body_GetPosition(t.body);
    const float a = b2Rot_GetAngle(b2Body_GetRotation(t.body));
    const float cs = std::cos(a), sn = std::sin(a);

    for (int i = 0; i < t.cellCount; ++i)
    {
        out[i] = { pos.x + t.cells[i].x * cs - t.cells[i].y * sn,
                           pos.y + t.cells[i].x * sn + t.cells[i].y * cs };

    }

}

void TetrominoManager::Init(b2WorldId world)
{
    m_world = world;
    m_nextType = RollType();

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
    m_score = ScoreState{};
    m_nextType = RollType();
    m_debris.Clear();

}

// True if a resting (or nearly resting) piece has a cell center inside the spawn zone.
// Active pieces are ignored; fast movers are ignored because they are passing through.
bool TetrominoManager::SpawnBlocked() const
{
    const auto& p = g_config.playfield;
    const auto& r = g_config.rules;
    const float maxV2 = r.spawnBlockMaxSpeed * r.spawnBlockMaxSpeed;

    for (const Tetromino& t : m_pieces)
    {
        if (t.state == TetrominoState::Removed || t.state == TetrominoState::Active
            || t.state == TetrominoState::Spawned || !b2Body_IsValid(t.body))
        {
            continue;

        }

        const b2Vec2 v = b2Body_GetLinearVelocity(t.body);
        if (v.x * v.x + v.y * v.y > maxV2)
        {
            continue;

        }

        b2Vec2 wc[kMaxCells];
        WorldCells(t, wc);
        for (int i = 0; i < t.cellCount; ++i)
        {
            if (std::fabs(wc[i].x - p.spawnX) <= r.spawnZoneHalfW
                && std::fabs(wc[i].y - p.spawnY) <= r.spawnZoneHalfH)
            {
                return true;

            }

        }

    }

    return false;

}

bool TetrominoManager::SpawnRandom()
{
    if (SpawnBlocked())
    {
        std::printf("Spawn blocked: stack has reached the spawn zone\n");
        return false;

    }

    // Spawn the previewed piece, then roll a new preview (a blocked spawn consumes nothing)
    const TetrominoType type = m_nextType;
    m_nextType = RollType();
    Spawn(type);
    return true;

}

void TetrominoManager::Spawn(TetrominoType type)
{
    // Control Release from Previous Piece
    if (Tetromino* prev = Current())
    {
        prev->state = TetrominoState::Falling;

    }

    const auto& p = g_config.playfield;

    Tetromino t;
    t.id = m_nextId++;
    t.type = type;
    t.cellCount = GetCellCount(type);
    t.cells = GetLocalCells(type);
    t.color = GetTetrominoColor(type);
    t.state = TetrominoState::Active;
    t.impulseAvailable = true;

    CreateBody(t, { p.spawnX, p.spawnY }, b2MakeRot(0.0f));

    m_pieces.push_back(t);
    m_currentIndex = (int)m_pieces.size() - 1;

    std::printf("Spawned piece %d (%s), impulse ready\n", t.id, GetTetrominoName(type));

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
    const float dv = (dir == ImpulseDir::Down) ? g_config.control.impulseDownDeltaV
        : g_config.control.impulseDeltaV;
    const float k = dv * mass;
    b2Body_ApplyLinearImpulseToCenter(t->body, { d.x * k, d.y * k }, true);

    t->impulseAvailable = false;

    if (dir == ImpulseDir::Down)
    {
        t->slamImmune = true;                // slam impacts never shatter this piece or what it hits
        b2Body_SetBullet(t->body, true);     // continuous collision vs dynamic bodies while slamming
        std::printf("SLAM! piece %d\n", t->id);

    }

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

            // Playfield Boundary Check (walls and the lid; the floor is at y < 0)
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

        // Slam immunity: an impact involving a slammed piece shatters neither piece
        bool slamHit = false;
        for (b2ShapeId sid : { h.shapeIdA, h.shapeIdB })
        {
            const int tag = (int)(uintptr_t)b2Body_GetUserData(b2Shape_GetBody(sid));
            if (tag > 0 && tag <= (int)m_pieces.size() && m_pieces[tag - 1].slamImmune)
            {
                slamHit = true;

            }

        }

        if (slamHit)
        {
            continue;

        }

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
    // (id, scores): eligibility is recorded now, before the neighbor revert in phase 3 can flip
    // another doomed piece from Settled to Falling.
    std::vector<std::pair<int, bool>> doomed;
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
            doomed.push_back({ id, t.state == TetrominoState::Settled });

        }

    }

    // 3) Deferred destruction: nothing above touched a body.
    bool lostControl = false;
    for (const auto& [id, scores] : doomed)
    {
        Tetromino& t = m_pieces[id - 1];
        if (!b2Body_IsValid(t.body))
        {
            continue;

        }

        b2Vec2 wc[kMaxCells];
        WorldCells(t, wc);
        const b2Vec2 center = b2Body_GetPosition(t.body);

        for (int i = 0; i < t.cellCount; ++i)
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

            b2Vec2 nc[kMaxCells];
            WorldCells(n, nc);
            bool near = false;
            for (int i = 0; i < t.cellCount && !near; ++i)
            {
                for (int j = 0; j < n.cellCount && !near; ++j)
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

        if (scores)
        {
            m_score.score += g_config.score.perShatter;
            std::printf("  +%d (settled piece shattered) | score %d\n", g_config.score.perShatter, m_score.score);

        }

        b2DestroyBody(t.body);
        t.body = b2_nullBodyId;
        t.state = TetrominoState::Removed;

    }

    return lostControl;

}

// Speed clamp and out-of-bounds failsafe. Runs after Shatter (which needs event shapes intact).
bool TetrominoManager::EnforceLimits()
{
    const auto& p = g_config.playfield;
    const float maxV = g_config.control.maxPieceSpeed;
    const float maxV2 = maxV * maxV;

    const float xMin = -p.killMargin;
    const float xMax = p.width + p.killMargin;
    const float yMin = -p.killMargin;
    const float yMax = p.ceilingY + 0.5f + p.killMargin;

    const Tetromino* cur = Current();   // resolve before any body is destroyed
    bool lostControl = false;

    for (Tetromino& t : m_pieces)
    {
        if (t.state == TetrominoState::Removed || !b2Body_IsValid(t.body))
        {
            continue;

        }

        const b2Vec2 pos = b2Body_GetPosition(t.body);
        const b2Vec2 v = b2Body_GetLinearVelocity(t.body);

        // Kill zone: quiet removal, no score, no debris
        if (pos.x < xMin || pos.x > xMax || pos.y < yMin || pos.y > yMax)
        {
            std::printf("Piece %d (%s) left the play area at (%.2f, %.2f), v=(%.2f, %.2f): removed\n",
                t.id, GetTetrominoName(t.type), pos.x, pos.y, v.x, v.y);

            if (&t == cur)
            {
                lostControl = true;

            }

            b2DestroyBody(t.body);
            t.body = b2_nullBodyId;
            t.state = TetrominoState::Removed;
            continue;

        }

        // Speed clamp (settled pieces are static, so they are skipped)
        if (t.state != TetrominoState::Settled)
        {
            const float s2 = v.x * v.x + v.y * v.y;
            if (s2 > maxV2)
            {
                const float k = maxV / std::sqrt(s2);
                b2Body_SetLinearVelocity(t.body, { v.x * k, v.y * k });

            }

        }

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
                t.slamImmune = false;               // slam is over once the piece has settled
                b2Body_SetBullet(t.body, false);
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

        b2Vec2 wc[kMaxCells];
        WorldCells(t, wc);
        for (int i = 0; i < t.cellCount; ++i)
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

// ---------------------------------------------------------------------------
// Body creation shared by Spawn and clearing rebuilds
// ---------------------------------------------------------------------------
void TetrominoManager::CreateBody(Tetromino& t, b2Vec2 pos, b2Rot rot)
{
    const auto& c = g_config.control;

    b2BodyDef bd = b2DefaultBodyDef();
    bd.type = b2_dynamicBody;
    bd.position = pos;
    bd.rotation = rot;   // fallback if this member is missing: drop it and call b2Body_SetTransform(t.body, pos, rot) below
    bd.angularDamping = c.angularDamping;
    bd.linearDamping = c.linearDamping;
    bd.userData = (void*)(uintptr_t)t.id;     // ID, never a raw pointer
    t.body = b2CreateBody(m_world, &bd);

    b2ShapeDef sd = MakeShapeDef(1.0f, 0.6f);
    sd.enableHitEvents = true;       // off by default in Box2D 3.x
    sd.enableContactEvents = true;   // needed by Conversion
    for (int i = 0; i < t.cellCount; ++i)
    {
        b2Polygon box = b2MakeOffsetBox(0.5f, 0.5f, t.cells[i], b2MakeRot(0.0f));
        t.shapes[i] = b2CreatePolygonShape(t.body, &sd, &box);

    }

}

// ---------------------------------------------------------------------------
// Clearing (feature 1): analytic band coverage from Settled pieces
// ---------------------------------------------------------------------------

// Sutherland-Hodgman against one horizontal half-plane. keepAbove: keep y >= v, else y <= v.
static int ClipHalfPlane(const b2Vec2* in, int n, b2Vec2* out, float v, bool keepAbove)
{
    int m = 0;
    for (int i = 0; i < n; ++i)
    {
        const b2Vec2 a = in[i];
        const b2Vec2 b = in[(i + 1) % n];
        const bool aIn = keepAbove ? (a.y >= v) : (a.y <= v);
        const bool bIn = keepAbove ? (b.y >= v) : (b.y <= v);

        if (aIn)
        {
            out[m++] = a;

        }

        if (aIn != bIn)
        {
            const float k = (v - a.y) / (b.y - a.y);
            out[m++] = { a.x + k * (b.x - a.x), v };

        }

    }

    return m;

}

// Area of a convex quad inside the horizontal strip y0 <= y <= y1.
static float AreaInBand(const b2Vec2 quad[4], float y0, float y1)
{
    b2Vec2 a[8], b[8];
    int n = ClipHalfPlane(quad, 4, a, y0, true);
    if (n < 3)
    {
        return 0.0f;

    }

    n = ClipHalfPlane(a, n, b, y1, false);
    if (n < 3)
    {
        return 0.0f;

    }

    float area = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const int j = (i + 1) % n;
        area += b[i].x * b[j].y - b[j].x * b[i].y;

    }

    return std::fabs(area) * 0.5f;

}

// Local cells sit on an integer lattice, so adjacent cells are exactly 1 apart on one axis.
static bool CellsAdjacent(b2Vec2 a, b2Vec2 b)
{
    return std::fabs(std::fabs(a.x - b.x) + std::fabs(a.y - b.y) - 1.0f) < 0.1f;

}

int TetrominoManager::UpdateClearing()
{
    const auto& cc = g_config.clear;
    const auto& p = g_config.playfield;

    if (cc.mode == 0)
    {
        m_bandCoverage.clear();
        return 0;

    }

    const float h = cc.bandHeight;
    const float step = cc.bandStep;
    const int nBands = std::max(1, (int)std::floor((p.height - h) / step + 1e-4f) + 1);

    // 1) Coverage per band from Settled pieces only
    std::vector<float> area((size_t)nBands, 0.0f);
    bool anySettled = false;

    for (const Tetromino& t : m_pieces)
    {
        if (t.state != TetrominoState::Settled || !b2Body_IsValid(t.body))
        {
            continue;

        }

        anySettled = true;

        b2Vec2 wc[kMaxCells];
        WorldCells(t, wc);
        const float ang = b2Rot_GetAngle(b2Body_GetRotation(t.body));
        const float cs = std::cos(ang), sn = std::sin(ang);

        static const float kOx[4] = { -0.5f,  0.5f, 0.5f, -0.5f };
        static const float kOy[4] = { -0.5f, -0.5f, 0.5f,  0.5f };

        for (int i = 0; i < t.cellCount; ++i)
        {
            b2Vec2 q[4];
            float yMin = 1e9f, yMax = -1e9f;
            for (int k = 0; k < 4; ++k)
            {
                q[k] = { wc[i].x + kOx[k] * cs - kOy[k] * sn,
                         wc[i].y + kOx[k] * sn + kOy[k] * cs };
                yMin = std::min(yMin, q[k].y);
                yMax = std::max(yMax, q[k].y);

            }

            const int kLo = std::max(0, (int)std::floor((yMin - h) / step));
            const int kHi = std::min(nBands - 1, (int)std::floor(yMax / step));
            for (int k = kLo; k <= kHi; ++k)
            {
                area[(size_t)k] += AreaInBand(q, k * step, k * step + h);

            }

        }

    }

    const float bandArea = p.width * h;
    m_bandCoverage.assign((size_t)nBands, 0.0f);
    for (int k = 0; k < nBands; ++k)
    {
        m_bandCoverage[(size_t)k] = area[(size_t)k] / bandArea;

    }

    if (!anySettled)
    {
        return 0;

    }

    // 2) Pick full bands, lowest first. From the first band that qualifies, climb to the local
    //    coverage maximum so the band lines up with the actual row; never overlap a chosen band.
    struct Band { float y0, y1, coverage; };
    std::vector<Band> chosen;
    float lastTop = -1e9f;

    for (int k = 0; k < nBands; ++k)
    {
        if (k * step < lastTop - 1e-4f || m_bandCoverage[(size_t)k] < cc.coverage)
        {
            continue;

        }

        while (k + 1 < nBands && m_bandCoverage[(size_t)k + 1] > m_bandCoverage[(size_t)k] + 1e-4f)
        {
            ++k;

        }

        const float y0 = k * step;
        chosen.push_back({ y0, y0 + h, m_bandCoverage[(size_t)k] });
        lastTop = y0 + h;
        k = (int)std::ceil((lastTop - 1e-4f) / step) - 1;   // loop ++ lands on the first band above this one

    }

    if (chosen.empty())
    {
        return 0;

    }

    // 3) Remove cells whose center lies in a chosen band; wake everything above the lowest band
    const float lowY0 = chosen.front().y0;
    auto inBand = [&](float y)
        {
            for (const Band& b : chosen)
            {
                if (y >= b.y0 && y < b.y1)
                {
                    return true;

                }

            }

            return false;

        };

    std::vector<Tetromino> rebuilt;   // appended after the loop (no push_back into m_pieces while iterating)
    int cellsRemoved = 0;

    for (Tetromino& t : m_pieces)
    {
        if (t.state != TetrominoState::Settled || !b2Body_IsValid(t.body))
        {
            continue;

        }

        b2Vec2 wc[kMaxCells];
        WorldCells(t, wc);

        bool remove[kMaxCells] = {};
        int removedCount = 0;
        float maxY = -1e9f;
        for (int i = 0; i < t.cellCount; ++i)
        {
            if (inBand(wc[i].y))
            {
                remove[i] = true;
                ++removedCount;

            }

            maxY = std::max(maxY, wc[i].y);

        }

        // Untouched piece: wake it if it sits above the cleared band so the stack collapses
        if (removedCount == 0)
        {
            if (maxY > lowY0)
            {
                b2Body_SetType(t.body, b2_dynamicBody);
                b2Body_SetAwake(t.body, true);
                t.state = TetrominoState::Falling;
                t.settleTimer = 0.0f;

            }

            continue;

        }

        const b2Vec2 pos = b2Body_GetPosition(t.body);
        cellsRemoved += removedCount;

        // Tier 1 fallback: any cell in a cleared band removes the whole piece
        if (cc.mode == 1)
        {
            for (int i = 0; i < t.cellCount; ++i)
            {
                m_debris.Burst(wc[i], pos, t.color);

            }

            b2DestroyBody(t.body);
            t.body = b2_nullBodyId;
            t.state = TetrominoState::Removed;
            continue;

        }

        // Tier 2: debris for removed cells, then rebuild survivors as one body per connected component
        for (int i = 0; i < t.cellCount; ++i)
        {
            if (remove[i])
            {
                m_debris.Burst(wc[i], pos, t.color);

            }

        }

        int label[kMaxCells];
        for (int i = 0; i < kMaxCells; ++i)
        {
            label[i] = -1;

        }

        int nComp = 0;
        for (int i = 0; i < t.cellCount; ++i)
        {
            if (remove[i] || label[i] >= 0)
            {
                continue;

            }

            int stack[kMaxCells];
            int sp = 0;
            label[i] = nComp;
            stack[sp++] = i;
            while (sp > 0)
            {
                const int a = stack[--sp];
                for (int j = 0; j < t.cellCount; ++j)
                {
                    if (!remove[j] && label[j] < 0 && CellsAdjacent(t.cells[a], t.cells[j]))
                    {
                        label[j] = nComp;
                        stack[sp++] = j;

                    }

                }

            }

            ++nComp;

        }

        const b2Rot rot = b2Body_GetRotation(t.body);
        const float ang = b2Rot_GetAngle(rot);
        const float cs = std::cos(ang), sn = std::sin(ang);

        for (int comp = 0; comp < nComp; ++comp)
        {
            // Recenter the component on its own centroid (rotation is unchanged)
            float mx = 0.0f, my = 0.0f;
            int count = 0;
            for (int i = 0; i < t.cellCount; ++i)
            {
                if (label[i] == comp)
                {
                    mx += t.cells[i].x;
                    my += t.cells[i].y;
                    ++count;

                }

            }

            mx /= (float)count;
            my /= (float)count;

            Tetromino n;
            n.id = m_nextId++;
            n.type = t.type;
            n.color = t.color;
            n.state = TetrominoState::Falling;
            n.impulseAvailable = false;
            n.cellCount = count;

            int w = 0;
            for (int i = 0; i < t.cellCount; ++i)
            {
                if (label[i] == comp)
                {
                    n.cells[w++] = { t.cells[i].x - mx, t.cells[i].y - my };

                }

            }

            const b2Vec2 npos = { pos.x + mx * cs - my * sn, pos.y + mx * sn + my * cs };
            CreateBody(n, npos, rot);
            rebuilt.push_back(n);

        }

        b2DestroyBody(t.body);
        t.body = b2_nullBodyId;
        t.state = TetrominoState::Removed;

    }

    for (const Tetromino& n : rebuilt)
    {
        m_pieces.push_back(n);   // ids were assigned in this order, so m_pieces[id - 1] still holds

    }

    for (const Band& b : chosen)
    {
        std::printf("LINE CLEARED: y=[%.1f, %.1f], coverage %.2f\n", b.y0, b.y1, b.coverage);

    }

    std::printf("  %d cells removed, %d piece(s) rebuilt (mode %d)\n",
        cellsRemoved, (int)rebuilt.size(), cc.mode);

    const int lines = (int)chosen.size();
    m_score.linesCleared += lines;
    m_score.score += lines * g_config.score.perClear;
    std::printf("  +%d | score %d, lines %d\n", lines * g_config.score.perClear, m_score.score, m_score.linesCleared);

    return lines;

}

// ---------------------------------------------------------------------------
// Next-piece queue
// ---------------------------------------------------------------------------
TetrominoType TetrominoManager::RollType()
{
    // Weighted pick so the big pentominoes are rarer than the small pieces
    const auto& w = g_config.spawn.weight;
    std::discrete_distribution<int> d(std::begin(w), std::end(w));
    return (TetrominoType)d(m_rng);

}

// ---------------------------------------------------------------------------
// DEBUG ONLY: build test rows so clearing can be exercised without lucky RNG stacking
// ---------------------------------------------------------------------------
void TetrominoManager::DebugFillRow(int row, int gapCol)
{
    const int cols = (int)g_config.playfield.width;

    for (int col = 0; col < cols; ++col)
    {
        if (col == gapCol)
        {
            continue;

        }

        Tetromino n;
        n.id = m_nextId++;
        n.type = TetrominoType::Monomino;
        n.color = GetTetrominoColor(n.type);
        n.cellCount = GetCellCount(n.type);
        n.cells = GetLocalCells(n.type);
        n.impulseAvailable = false;

        CreateBody(n, { col + 0.5f, row + 0.5f }, b2MakeRot(0.0f));
        b2Body_SetType(n.body, b2_staticBody);
        n.state = TetrominoState::Settled;
        m_pieces.push_back(n);

    }

    std::printf("DEBUG: filled row %d (gap column %d)\n", row, gapCol);

}