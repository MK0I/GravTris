#pragma once
#include <vector>

struct Color { float r, g, b, a; };

struct Camera
{
    float centerX = 0.0f;
    float centerY = 0.0f;
    float viewHeight = 30.0f;   // world meters visible vertically
};

class Renderer
{
    public:
        bool Init();
        void Shutdown();

        void BeginFrame(int fbWidth, int fbHeight, const Camera& cam);
        void DrawQuad(float cx, float cy, float hx, float hy, float angle, Color c);
        void EndFrame();

    private:
        struct Vertex { float x, y, r, g, b, a; };

        unsigned int m_program = 0;
        unsigned int m_vao = 0;
        unsigned int m_vbo = 0;
        int m_uCenter = -1;
        int m_uScale = -1;

        std::vector<Vertex> m_verts;
        Camera m_cam;
        float  m_aspect = 1.0f;

};