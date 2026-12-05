#pragma once

struct GLFWwindow;

struct InputState
{
    // Held Controls
    bool rotateCCW = false;         // Q
    bool rotateCW = false;          // E

    // Tap Controls
    bool impulseLeft = false;       // A
    bool impulseDown = false;       // S
    bool impulseRight = false;      // D
    bool spawn = false;             // Space (Debug Spawn Key)
    bool debugFillGap = false;      // F (Debug | Spawn row with gap at column 4
    bool debugFillFull = false;     // G (Debug | Spawn complete row
    bool toggleBands = false;       // H (Debug | Toggle | Show/hide the row coverage gauge
    bool quit = false;              // Esc
};

class Input
{
public:
    InputState Poll(GLFWwindow* window);

private:
    bool Edge(GLFWwindow* window, int key, int slot);
    bool m_prev[8] = {};
};