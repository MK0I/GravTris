#pragma once

// Central tunables (spec section 17). Units: meters, seconds, radians.
// 1 tetromino cell = 1 meter.
struct GameConfig
{
    struct PhysicsCfg
    {
        float gravityX = 0.0f;
        float gravityY = -3.0f;
        float fixedTimestep = 1.0f / 60.0f;
        int   subSteps = 4;
        float maxFrameTime = 0.25f;
    } physics;

    struct ControlCfg
    {
        float torqueAccel = 10.0f;  // rad/s^2 while Q/E held (inertia-scaled)
        float angularDamping = 0.8f;   // per-second damping after release
        float maxAngularVelocity = 6.0f;   // rad/s cap
        float impulseDeltaV = 4.0f;   // m/s velocity change from A/S/D (mass-scaled)
        float linearDamping = 0.0f;

        // M3: handoff (Decision A)
        float handoffDelay = 0.5f;    // s after first contact before control passes on
        float handoffTimeout = 10.0f; // s, control released even without contact

        // M3: settlement
        float settleLinearSpeed = 0.15f;  // m/s
        float settleAngularSpeed = 0.15f; // rad/s
        float settleTime = 0.75f;         // s of calm contact before freezing to static
    } control;

    struct PlayfieldCfg
    {
        float width = 10.0f;
        float height = 24.0f;
        float wallThickness = 1.0f;
        float spawnX = 5.0f;
        float spawnY = 21.0f;
    } playfield;

    // M4: shattering
    struct ShatterCfg
    {
        float chance = 0.6f;   // roll per piece (once per step) when its threshold is exceeded
        // Order matches TetrominoType: I O T S Z J L. Approach speed in m/s.
        float speed[7] = { 6.5f, 10.0f, 8.0f, 8.5f, 8.5f, 8.0f, 8.0f };
        float neighborRange = 1.5f;  // center distance used to wake settled neighbors
    } shatter;

    // M5: game over
    struct RulesCfg
    {
        float overflowY = 18.0f;     // resting piece top above this height = overflow
        float gameOverDelay = 2.0f;  // s the overflow must persist
    } rules;

    struct WindowCfg
    {
        int         width = 720;
        int         height = 900;
        const char* title = "Physics Tetris";
    } window;
};

inline GameConfig g_config;