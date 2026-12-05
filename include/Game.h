#pragma once
#include <box2d/box2d.h>
#include <string>
#include "Input.h"
#include "PhysicsWorld.h"
#include "Playfield.h"
#include "TetrominoManager.h"
#include "Renderer.h"

struct GLFWwindow;

// Read-only snapshot for the HUD. The window title and preview only read this, so a
// Dear ImGui panel can replace them later without touching gameplay.
struct HudState
{
    int           score = 0;
    int           lines = 0;
    TetrominoType next = TetrominoType::T;
    bool          impulseAvailable = false;
    bool          gameOver = false;
};

class Game
{
public:
    bool Init();
    void Run();
    void Shutdown();

private:
    void HandleOneShotInput(const InputState& in);
    void SpawnNext();      // spawns a piece, or ends the game if the spawn zone is blocked
    HudState GetHud();
    void UpdateTitle();    // score, lines, impulse and next piece in the window title
    void Render();

    GLFWwindow* m_window = nullptr;
    Input             m_input;
    PhysicsWorld      m_physics;
    Playfield         m_playfield;
    TetrominoManager  m_tetrominoes;
    Renderer          m_renderer;
    bool              m_gameOver = false;
    bool              m_showBands = true;   // debug coverage gauge (H toggles)
    int               m_debugRow = 0;   // next row for the F/G debug fills
    std::string       m_lastTitle;
};