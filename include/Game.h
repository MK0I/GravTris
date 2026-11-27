#pragma once
#include <box2d/box2d.h>
#include "Input.h"
#include "PhysicsWorld.h"
#include "Playfield.h"
#include "TetrominoManager.h"
#include "Renderer.h"

struct GLFWwindow;

class Game
{
    public:
        bool Init();
        void Run();
        void Shutdown();

    private:
        void HandleOneShotInput(const InputState& in);
        void Render();

        GLFWwindow* m_window = nullptr;
        Input             m_input;
        PhysicsWorld      m_physics;
        Playfield         m_playfield;
        TetrominoManager  m_tetrominoes;
        Renderer          m_renderer;
};