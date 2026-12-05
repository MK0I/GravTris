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
    bool debugFillGap = false;   // F (temporary: fill next row up, gap at column 4)
    bool debugFillFull = false;  // G (temporary: fill next row up completely, clears at once)
    bool toggleBands = false;    // H (debug: show/hide the row coverage gauge)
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