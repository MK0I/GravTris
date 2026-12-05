#pragma once

// Box2D Units: meters, seconds, radians.
// 1 tetromino cell = 1 meter.
struct GameConfig
{
    struct PhysicsCfg
    {
        float gravityX = 0.0f;
        float gravityY = -3.0f;
        float fixedTimestep = 1.0f / 120.0f;  // 120 Hz: a 37 m/s slam moves ~0.3 m per step (was 0.6 m at 60 Hz)
        int   subSteps = 4;
        float maxFrameTime = 0.25f;
    } physics;

    struct ControlCfg
    {
        float torqueAccel = 10.0f;  // rad/s^2 while Q/E held (inertia-scaled)
        float angularDamping = 0.8f;   // per-second damping after release
        float maxAngularVelocity = 6.0f;   // rad/s cap
        float impulseDeltaV = 4.0f;   // m/s velocity change from A/D sideways (mass-scaled)
        float impulseDownDeltaV = 35.0f; // m/s velocity change from S (strong slam, mass-scaled)
        float linearDamping = 0.0f;
        float maxPieceSpeed = 60.0f;  // m/s linear speed cap (anti-fling); keep above impulseDownDeltaV + fall speed

        float handoffDelay = 0.5f;    // s after first contact before control passes on
        float handoffTimeout = 10.0f; // s, control released even without contact

        float settleLinearSpeed = 0.15f;  // m/s
        float settleAngularSpeed = 0.15f; // rad/s
        float settleTime = 0.75f;         // s of calm contact before freezing to static
    } control;

    struct PlayfieldCfg
    {
        float width = 10.0f;
        float height = 30.0f;
        float wallThickness = 1.0f;
        float spawnX = 5.0f;
        float spawnY = 27.0f;
        float ceilingY = 31.5f;    // center Y of the invisible lid; must equal height + 1.5 to touch the wall tops
        float killMargin = 1.5f;   // m beyond the walls/floor/lid where a piece is silently removed
    } playfield;

    // M4: shattering
    struct ShatterCfg
    {
        float chance = 0.5f;   // roll per piece (once per step) when its threshold is exceeded
        // Order matches TetrominoType. Approach speed in m/s. Placeholders for the new shapes: tune by playing.
        //                I     O      T     S     Z     J     L
        float speed[16] = { 6.5f, 10.0f, 8.0f, 8.5f, 8.5f, 8.0f, 8.0f,
            //                Mono  Domino I3    V3    U     X     P     Q     T5
                              7.0f, 7.5f,  7.5f, 8.0f, 8.5f, 9.0f, 8.5f, 8.5f, 8.0f };
        float neighborRange = 1.5f;  // center distance used to wake settled neighbors
    } shatter;

    // M5: game over
    struct RulesCfg
    {
        float overflowY = 25.0f;     // resting piece top above this height = overflow (= spawnY - spawnZoneHalfH)
        float gameOverDelay = 1.5f;  // s the overflow must persist
        float spawnZoneHalfW = 2.5f; // spawn-blocked box around the spawn point (half width)
        float spawnZoneHalfH = 2.0f; // spawn-blocked box around the spawn point (half height)
        float spawnBlockMaxSpeed = 2.0f; // m/s: faster pieces are passing through, not blocking
    } rules;

    // Feature 2: scoring
    struct ScoreCfg
    {
        int perClear = 100;    // per cleared band (line)
        int perShatter = 50;   // per shattered piece that was Settled when it shattered
    } score;

    // Feature 1: row clearing
    struct ClearCfg
    {
        int   mode = 2;            // 0 = off, 1 = whole-piece removal (Tier 1 fallback), 2 = cell-level (Tier 2)
        float coverage = 0.8f;     // fraction of a band's area that must be filled by Settled cells
        float bandHeight = 1.0f;   // m
        float bandStep = 0.1f;     // m between band starts; fine steps let rows that rest off the 1 m grid still match
    } clear;

    // Relative spawn odds per TetrominoType (same order as shatter.speed). Not normalized.
    struct SpawnCfg
    {
        //                 I     O     T     S     Z     J     L
        float weight[16] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
            //                 Mono  Domino I3    V3    U     X     P     Q     T5
                               0.5f, 0.7f,  0.7f, 0.8f, 0.5f, 0.4f, 0.6f, 0.6f, 0.5f };
    } spawn;

    struct WindowCfg
    {
        int         width = 720;
        int         height = 900;
        const char* title = "GravTris: A Physics-Based Tetris Game";
    } window;
};

inline GameConfig g_config;