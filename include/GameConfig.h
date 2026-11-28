#pragma once

// Box2D Units: meters, seconds, radians.
// 1 tetromino cell = 1 meter.
struct GameConfig
{
    struct PhysicsCfg
    {
        float gravityX = 0.0f;
        float gravityY = -1.0f;
        float fixedTimestep = 1.0f / 60.0f;
        int subSteps = 4;
        float maxFrameTime = 0.25f;
    } physics;

    struct ControlCfg
    {
        float torqueAccel = 10.0f;  // rad/s^2 while rotation is active (inertia-scaled)
        float angularDamping = 0.8f;   // per-second rotation damping after release
        float maxAngularVelocity = 6.0f;   // rad/s cap
        float impulseDeltaV = 50.0f;   // m/s velocity change impulse control
        float linearDamping = 0.0f;

        
        float handoffDelay = 0.5f;    // s after first contact before control passes on
        float handoffTimeout = 10.0f; // s, control released even without contact


        float settleLinearSpeed = 0.15f;  // m/s
        float settleAngularSpeed = 0.15f; // rad/s
        float settleTime = 0.75f;         // s buffer before conversion
    } control;

    struct PlayfieldCfg
    {
        float width = 10.0f;
        float height = 24.0f;
        float wallThickness = 1.0f;
        float spawnX = 5.0f;
        float spawnY = 21.0f;
    } playfield;

    // Shatter Config
    struct ShatterCfg
    {
        float chance = 0.3f;   // Percentage Roll for Shatter Mechanic
        // Order matches TetrominoType: I O T S Z J L. Approach Speed Thresholds in m/s.
        float speed[7] = { 6.5f, 10.0f, 8.0f, 8.5f, 8.5f, 8.0f, 8.0f };
        float neighborRange = 1.5f;  // Center Distance Reference to Reconvert S->D
    } shatter;

    // Game Over Config
    struct RulesCfg
    {
        float overflowY = 18.0f;     // resting piece top above this height = overflow
        float gameOverDelay = 2.0f;  // s the overflow must persist
    } rules;

    struct WindowCfg
    {
        int         width = 720;
        int         height = 900;
        const char* title = "GravTris: A Physics-Based Tetris Game";
    } window;
};

inline GameConfig g_config;