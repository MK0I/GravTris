#include "Input.h"
#include <GLFW/glfw3.h>

bool Input::Edge(GLFWwindow* w, int key, int slot)
{
    const bool down = glfwGetKey(w, key) == GLFW_PRESS;
    const bool pressed = down && !m_prev[slot];
    m_prev[slot] = down;
    return pressed;

}

InputState Input::Poll(GLFWwindow* w)
{
    InputState s;
    s.rotateCCW = glfwGetKey(w, GLFW_KEY_Q) == GLFW_PRESS;
    s.rotateCW = glfwGetKey(w, GLFW_KEY_E) == GLFW_PRESS;
    s.impulseLeft = Edge(w, GLFW_KEY_A, 0);
    s.impulseDown = Edge(w, GLFW_KEY_S, 1);
    s.impulseRight = Edge(w, GLFW_KEY_D, 2);
    s.spawn = Edge(w, GLFW_KEY_SPACE, 3);
    s.debugFillGap = Edge(w, GLFW_KEY_F, 4);
    s.debugFillFull = Edge(w, GLFW_KEY_G, 5);
    s.toggleBands = Edge(w, GLFW_KEY_H, 6);
    s.quit = glfwGetKey(w, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    return s;

}