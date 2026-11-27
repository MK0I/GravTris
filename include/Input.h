#pragma once

struct GLFWwindow;

struct InputState
{
    // Held Controls
    bool rotateCCW = false;   // Q
    bool rotateCW = false;   // E

    // Tap Controls
    bool impulseLeft = false;  // A
    bool impulseDown = false;  // S
    bool impulseRight = false;  // D
    bool spawn = false;  // Space (temporary test key)
    bool quit = false;  // Esc
};

class Input
{
    public:
        InputState Poll(GLFWwindow* window);

    private:
        bool Edge(GLFWwindow* window, int key, int slot);
        bool m_prev[8] = {};
};