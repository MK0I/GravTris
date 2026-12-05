#include "Game.h"
#include "GameConfig.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <algorithm>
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
    SpawnNext();

    return true;

}

// Piece Spawner | If spawn zone is blocked, declare Game Over
void Game::SpawnNext()
{
    if (!m_tetrominoes.SpawnRandom())
    {
        m_gameOver = true;
        std::printf("=== GAME OVER === (R to restart, Esc to quit)\n");

    }

}

void Game::HandleOneShotInput(const InputState& in)
{
    if (in.spawn)
    {
        SpawnNext(); // Debug Spawn

    }

    if (in.toggleBands)
    {
        m_showBands = !m_showBands;

    }

    if (in.debugFillGap)
    {
        m_tetrominoes.DebugFillRow(m_debugRow++, 4);   // DEBUG | Line Clear Test

    }

    if (in.debugFillFull)
    {
        m_tetrominoes.DebugFillRow(m_debugRow++, -1);  // DEBUG | Line Clear Test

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
            m_gameOver = false;
            m_debugRow = 0;
            SpawnNext();
            accumulator = 0.0;
            prev = glfwGetTime();
            std::printf("=== RESTART ===\n");

        }

        if (!m_gameOver)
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

        while (!m_gameOver && accumulator >= dt)
        {
            m_tetrominoes.ApplyTorque(torqueDir);                   // once per physics step
            m_physics.Step(dt);
            m_tetrominoes.ClampAngularVelocity();

            const bool released = m_tetrominoes.Conversion(dt);     // reads events: must come first Event Reader
            bool lost = m_tetrominoes.Shatter();                    // may destroy bodies (reads events)
            lost = m_tetrominoes.EnforceLimits() || lost;           // speed clamp + kill zone, after Shatter

            if (released || lost)
            {
                SpawnNext();       // one spawn even if several fire; may end the game

            }

            m_tetrominoes.PieceSetting(dt);
            m_tetrominoes.UpdateClearing();   // returns lines cleared this step (used for scoring next)
            m_tetrominoes.Debris().Update(dt);

            if (!m_gameOver && m_tetrominoes.UpdateOverflow(dt))
            {
                m_gameOver = true;
                std::printf("=== GAME OVER === (R to restart, Esc to quit)\n");

            }

            accumulator -= dt;

        }

        if (m_gameOver)
        {
            accumulator = 0.0;

        }

        UpdateTitle();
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

        for (int ci = 0; ci < t.cellCount; ++ci)
        {
            const b2Vec2& c = t.cells[ci];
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

    // DEBUG | Row Coverage Gauge | One bar per band beside the right wall, green once it reaches the clear threshold
    if (m_showBands)
    {
        const auto& cc = g_config.clear;
        const std::vector<float>& cov = m_tetrominoes.BandCoverage();
        const float x0 = 11.4f, scale = 1.4f;

        for (size_t k = 0; k < cov.size(); ++k)
        {
            if (cov[k] < 0.02f)
            {
                continue;

            }

            const float c = std::min(cov[k], 1.2f);
            const float cy = (float)k * cc.bandStep + cc.bandHeight * 0.5f;
            const Color col = cov[k] >= cc.coverage ? Color{ 0.30f, 0.90f, 0.40f, 0.9f }
                : cov[k] >= 0.6f ? Color{ 0.95f, 0.70f, 0.20f, 0.8f }
            : Color{ 0.45f, 0.45f, 0.55f, 0.6f };
            m_renderer.DrawQuad(x0 + c * scale * 0.5f, cy, c * scale * 0.5f, cc.bandStep * 0.5f, 0.0f, col);

        }

        // Threshold marker
        m_renderer.DrawQuad(x0 + cc.coverage * scale, p.height * 0.5f, 0.02f, p.height * 0.5f, 0.0f,
            { 0.9f, 0.9f, 0.9f, 0.5f });

    }

    // DEBUG | Piece preview and Impulse indicator
    {
        const HudState hud = GetHud();
        const float px = 14.8f, py = 24.0f;

        m_renderer.DrawQuad(px, py, 2.6f, 2.6f, 0.0f, { 0.12f, 0.12f, 0.17f, 1.0f });

        const CellArray cells = GetLocalCells(hud.next);
        const int n = GetCellCount(hud.next);
        const TetColor tc = GetTetrominoColor(hud.next);
        for (int i = 0; i < n; ++i)
        {
            m_renderer.DrawQuad(px + cells[i].x, py + cells[i].y, 0.47f, 0.47f, 0.0f, { tc.r, tc.g, tc.b, 1.0f });

        }

        const Color ind = hud.impulseAvailable ? Color{ 0.30f, 0.85f, 0.40f, 1.0f }
        : Color{ 0.35f, 0.35f, 0.40f, 1.0f };
        m_renderer.DrawQuad(px, py - 3.6f, 1.2f, 0.3f, 0.0f, ind);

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

HudState Game::GetHud()
{
    HudState h;
    const ScoreState& sc = m_tetrominoes.Score();
    h.score = sc.score;
    h.lines = sc.linesCleared;
    h.next = m_tetrominoes.NextType();

    const Tetromino* cur = m_tetrominoes.Current();
    h.impulseAvailable = cur && cur->impulseAvailable;
    h.gameOver = m_gameOver;
    return h;

}

void Game::UpdateTitle()
{
    const HudState h = GetHud();

    char buf[256];
    if (h.gameOver)
    {
        std::snprintf(buf, sizeof(buf), "%s | GAME OVER | Score %d | Lines %d | R to restart",
            g_config.window.title, h.score, h.lines);

    }
    else
    {
        std::snprintf(buf, sizeof(buf), "%s | Score %d | Lines %d | Boost %s | Next %s",
            g_config.window.title, h.score, h.lines,
            h.impulseAvailable ? "AVAILABLE" : "spent", GetTetrominoName(h.next));

    }

    if (m_lastTitle != buf)
    {
        m_lastTitle = buf;
        glfwSetWindowTitle(m_window, buf);

    }

}