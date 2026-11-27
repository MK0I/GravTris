#include "Renderer.h"
#include <glad/glad.h>
#include <cmath>
#include <cstdio>

static const char* kVS = R"(#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec4 aColor;
uniform vec2 uCenter;
uniform vec2 uScale;
out vec4 vColor;
void main()
{
    vColor = aColor;
    gl_Position = vec4((aPos - uCenter) * uScale, 0.0, 1.0);
})";

static const char* kFS = R"(#version 330 core
in vec4 vColor;
out vec4 FragColor;
void main() { FragColor = vColor; })";

static unsigned int Compile(unsigned int type, const char* src)
{
    unsigned int s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    int ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char log[1024];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Shader compile error: %s\n", log);

    }

    return s;

}

bool Renderer::Init()
{
    unsigned int vs = Compile(GL_VERTEX_SHADER, kVS);
    unsigned int fs = Compile(GL_FRAGMENT_SHADER, kFS);
    m_program = glCreateProgram();
    glAttachShader(m_program, vs);
    glAttachShader(m_program, fs);
    glLinkProgram(m_program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    int ok = 0;
    glGetProgramiv(m_program, GL_LINK_STATUS, &ok);

    if (!ok)
    { 
        std::fprintf(stderr, "Shader link error\n");
        return false;

    }

    m_uCenter = glGetUniformLocation(m_program, "uCenter");
    m_uScale = glGetUniformLocation(m_program, "uScale");

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    return true;

}

void Renderer::Shutdown()
{
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    if (m_program) glDeleteProgram(m_program);
    m_vbo = m_vao = m_program = 0;

}

void Renderer::BeginFrame(int fbW, int fbH, const Camera& cam)
{
    if (fbH <= 0) fbH = 1;
    m_cam = cam;
    m_aspect = (float)fbW / (float)fbH;
    glViewport(0, 0, fbW, fbH);
    glClearColor(0.07f, 0.07f, 0.10f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    m_verts.clear();

}

void Renderer::DrawQuad(float cx, float cy, float hx, float hy, float angle, Color c)
{
    const float cs = std::cos(angle), sn = std::sin(angle);
    const float lx[4] = { -hx,  hx, hx, -hx };
    const float ly[4] = { -hy, -hy, hy,  hy };

    Vertex v[4];
    for (int i = 0; i < 4; ++i)
    {
        v[i] = { cx + lx[i] * cs - ly[i] * sn,
                 cy + lx[i] * sn + ly[i] * cs,
                 c.r, c.g, c.b, c.a };
    }

    const int idx[6] = { 0, 1, 2, 0, 2, 3 };

    for (int i : idx) m_verts.push_back(v[i]);

}

void Renderer::EndFrame()
{
    if (m_verts.empty())
    {
        return;

    }

    glUseProgram(m_program);
    const float sy = 2.0f / m_cam.viewHeight;
    const float sx = sy / m_aspect;
    glUniform2f(m_uCenter, m_cam.centerX, m_cam.centerY);
    glUniform2f(m_uScale, sx, sy);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, m_verts.size() * sizeof(Vertex), m_verts.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (int)m_verts.size());
    glBindVertexArray(0);

}