#pragma once
#include <box2d/box2d.h>
#include <string>
#include "Input.h"
#include "PhysicsWorld.h"
#include "Playfield.h"
#include "TetrominoManager.h"
#include "Renderer.h"

struct GLFWwindow;

// Read-only snapshot for the HUD. For window title and preview
// Left open for DearImGui integration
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
    void SpawnNext();      // Piece Spawner | Ends the game if the spawn zone is blocked
    HudState GetHud();
    void UpdateTitle();    // Score, Lines, Boost, and Next Piece in the Window title
    void Render();

    GLFWwindow* m_window = nullptr;
    Input             m_input;
    PhysicsWorld      m_physics;
    Playfield         m_playfield;
    TetrominoManager  m_tetrominoes;
    Renderer          m_renderer;
    bool              m_gameOver = false;
    bool              m_showBands = true;       // Debug | Coverage gauge
    int               m_debugRow = 0;           // Debug | Spawn row for the F/G debug fills
    std::string       m_lastTitle;

};