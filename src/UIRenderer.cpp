#include "UIRenderer.h"
#include "Shader.h"
#include "Block.h"      // ATLAS_TILES
#include <GL/glew.h>
using namespace std;

constexpr int FLOATS_PER_VERTEX = 8;

UIRenderer::UIRenderer() {
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

    GLsizei stride = FLOATS_PER_VERTEX * sizeof(float);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)0);                     // pos
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(float)));   // uv
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride, (void*)(4 * sizeof(float)));   // colour
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

UIRenderer::~UIRenderer() {
    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);
}

void UIRenderer::quad(float x, float y, float w, float h,
                      float u0, float v0, float u1, float v1, const glm::vec4& c) {
    // screen y goes DOWN but texture v goes UP → the top edge (y) gets v1
    float x1 = x + w, y1 = y + h;
    float p[6][4] = {
        { x,  y,  u0, v1 }, { x,  y1, u0, v0 }, { x1, y1, u1, v0 },
        { x1, y1, u1, v0 }, { x1, y,  u1, v1 }, { x,  y,  u0, v1 },
    };
    for (auto& v : p) {
        m_verts.insert(m_verts.end(), { v[0], v[1], v[2], v[3], c.r, c.g, c.b, c.a });
    }
}

void UIRenderer::rect(float x, float y, float w, float h, const glm::vec4& color) {
    quad(x, y, w, h, -1.0f, -1.0f, -1.0f, -1.0f, color);   // -1 = "no texture"
}

void UIRenderer::tile(float x, float y, float w, float h, int tile, const glm::vec4& tint) {
    const float T = 1.0f / ATLAS_TILES;
    float u0 = (tile % ATLAS_TILES) * T;
    float v0 = 1.0f - (tile / ATLAS_TILES + 1) * T;   // same formula as Chunk.cpp
    quad(x, y, w, h, u0, v0, u0 + T, v0 + T, tint);
}

void UIRenderer::border(float x, float y, float w, float h, float t, const glm::vec4& c) {
    rect(x,         y,         w, t, c);   // top
    rect(x,         y + h - t, w, t, c);   // bottom
    rect(x,         y,         t, h, c);   // left
    rect(x + w - t, y,         t, h, c);   // right
}

void UIRenderer::flush(Shader& shader, const glm::mat4& screen) {
    if (m_verts.empty()) return;

    shader.use();
    shader.setMat4("uProjection", screen);

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, m_verts.size() * sizeof(float), m_verts.data(), GL_DYNAMIC_DRAW);

    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_verts.size() / FLOATS_PER_VERTEX));
    glBindVertexArray(0);

    m_verts.clear();   // keeps its capacity → no reallocation next frame
}