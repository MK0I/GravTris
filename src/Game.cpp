#include "Game.h"
#include "GameConfig.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdio>

bool Game::Init()
{
    if (!glfwInit())
    {
		std::fprintf(stderr, "GLFW init failed\n");
        return false;

    }
        
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    const auto& w = g_config.window;
    m_window = glfwCreateWindow(w.width, w.height, w.title, nullptr, nullptr);

    if (!m_window)
    { 
       std::fprintf(stderr, "Window creation failed\n");
       return false;

    }

    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::fprintf(stderr, "glad load failed\n");
        return false;

    }

    if (!m_renderer.Init())
    {
        return false;

    }

    if (!m_physics.Create())
    {
        std::fprintf(stderr, "Box2D world failed\n");
        return false;

    }

    m_playfield.Create(m_physics.Id());
    m_tetrominoes.Init(m_physics.Id());
    m_tetrominoes.SpawnRandom();

    return true;

}

void Game::HandleOneShotInput(const InputState& in)
{
    if (in.spawn)
    {
        m_tetrominoes.SpawnRandom(); // Debug Spawn

    }

    bool used = false;

    if (in.impulseLeft)
    {
        used = m_tetrominoes.TryApplyImpulse(ImpulseDir::Left);

    }
    else if (in.impulseDown)
    {
        used = m_tetrominoes.TryApplyImpulse(ImpulseDir::Down);

    }
    else if (in.impulseRight)
    {
        used = m_tetrominoes.TryApplyImpulse(ImpulseDir::Right);

    }

    if (used)
    {
        std::printf("Impulse used (spent until next piece)\n");

    }

}

void Game::Run()
{
    double prev = glfwGetTime();
    double accumulator = 0.0;
    const float dt = g_config.physics.fixedTimestep;

    bool gameOver = false;   // Local Game Over State (Separated from Menu)
    bool prevR = false;      // Fallback Detection for Restart

    while (!glfwWindowShouldClose(m_window))
    {
        glfwPollEvents();
        InputState in = m_input.Poll(m_window);

        if (in.quit)
        {
            glfwSetWindowShouldClose(m_window, GLFW_TRUE);

        }

        // Restart Key
        const bool rDown = glfwGetKey(m_window, GLFW_KEY_R) == GLFW_PRESS;
        const bool restart = rDown && !prevR;
        prevR = rDown;

        if (restart)
        {
            m_tetrominoes.Reset();
            m_tetrominoes.SpawnRandom();
            gameOver = false;
            accumulator = 0.0;
            prev = glfwGetTime();
            std::printf("=== RESTART ===\n");

        }

        if (!gameOver)
        {
            HandleOneShotInput(in);

        }

        const float torqueDir = (in.rotateCCW ? 1.0f : 0.0f) - (in.rotateCW ? 1.0f : 0.0f);

        double now = glfwGetTime();
        double frame = now - prev;
        prev = now;

        if (frame > g_config.physics.maxFrameTime)
        {
            frame = g_config.physics.maxFrameTime;

        }

        accumulator += frame;

        while (!gameOver && accumulator >= dt)
        {
            m_tetrominoes.ApplyTorque(torqueDir);        // once per physics step
            m_physics.Step(dt);
            m_tetrominoes.ClampAngularVelocity();

            const bool released = m_tetrominoes.Conversion(dt);   // reads events: must come first
            const bool lost = m_tetrominoes.Shatter();      // may destroy bodies

            if (released || lost)
            {
                m_tetrominoes.SpawnRandom();       // one spawn even if both fire

            }

            m_tetrominoes.PieceSetting(dt);
            m_tetrominoes.Debris().Update(dt);

            if (m_tetrominoes.UpdateOverflow(dt))
            {
                gameOver = true;
                std::printf("=== GAME OVER === (R to restart, Esc to quit)\n");

            }

            accumulator -= dt;

        }

        if (gameOver)
        {
            accumulator = 0.0;

        }

        Render();
        glfwSwapBuffers(m_window);

    }

}

void Game::Render()
{
    int fbW, fbH;
    glfwGetFramebufferSize(m_window, &fbW, &fbH);

    const auto& p = g_config.playfield;
    Camera cam;
    cam.centerX = p.width * 0.5f;
    cam.centerY = p.height * 0.5f;
    cam.viewHeight = p.height + 4.0f;

    m_renderer.BeginFrame(fbW, fbH, cam);

    m_renderer.DrawQuad(p.width * 0.5f, p.height * 0.5f,
        p.width * 0.5f, p.height * 0.5f, 0.0f, { 0.12f, 0.12f, 0.17f, 1.0f });

    for (const auto& r : m_playfield.Boundaries())
    {
        m_renderer.DrawQuad(r.cx, r.cy, r.hx, r.hy, 0.0f, { 0.35f, 0.35f, 0.40f, 1.0f });

    }
        
    const Tetromino* current = m_tetrominoes.Current();

    for (const Tetromino& t : m_tetrominoes.All())
    {
        if (!b2Body_IsValid(t.body))
        {
            continue;

        }

        const b2Vec2 pos = b2Body_GetPosition(t.body);
        const float  angle = b2Rot_GetAngle(b2Body_GetRotation(t.body));
        const float  cs = std::cos(angle), sn = std::sin(angle);

        // Visual Indicators
        float k = 1.0f;

        if (&t == current && !t.impulseAvailable)
        {
            k = 0.65f;

        }
            
        if (t.state == TetrominoState::Settled)
        {
            k = 0.5f;

        }
            
        Color col{ t.color.r * k, t.color.g * k, t.color.b * k, 1.0f };

        for (const b2Vec2& c : t.cells)
        {
            const float wx = pos.x + c.x * cs - c.y * sn;
            const float wy = pos.y + c.x * sn + c.y * cs;
            m_renderer.DrawQuad(wx, wy, 0.47f, 0.47f, angle, col);   // slight inset shows cell seams

        }

    }

    // Debris Effects
    for (const auto& d : m_tetrominoes.Debris().All())
    {
        const float a = d.life / d.maxLife;
        m_renderer.DrawQuad(d.x, d.y, d.size, d.size, d.rot, Color{ d.color.r, d.color.g, d.color.b, a });

    }

    m_renderer.EndFrame();

}

void Game::Shutdown()
{
    m_renderer.Shutdown();

    m_physics.Destroy();

    if (m_window)
    {
        glfwDestroyWindow(m_window);
    }
        
    glfwTerminate();

}