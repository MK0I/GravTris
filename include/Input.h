#pragma once

struct GLFWwindow;

// Snapshot of what the player wants this frame.
struct InputState
{
    // Continuous (held)
    bool rotateCCW = false;   // Q
    bool rotateCW = false;   // E

    // One-shot (press edge)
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