#include "TextRenderer.h"
#include <GL/glew.h>
#include <stb/stb_easy_font.h>
using namespace std;

// one stb_easy_font vertex: x, y, z floats (12 bytes) + 4 colour bytes = 16 bytes
constexpr int VERTEX_BYTES = 16;

TextRenderer::TextRenderer() : m_buffer(MAX_QUADS * 4 * VERTEX_BYTES) {
    // quad q uses vertices 4q..4q+3 → two triangles. Same for every frame, so build once.
    vector<unsigned int> indices;
    indices.reserve(MAX_QUADS * 6);
    for (unsigned int q = 0; q < MAX_QUADS; q++) {
        unsigned int b = q * 4;
        indices.insert(indices.end(), { b, b + 1, b + 2,  b + 2, b + 3, b });
    }

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_ebo);
    glBindVertexArray(m_vao);

    // reserve GPU space now (nullptr = no data yet), fill it every frame
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, m_buffer.size(), nullptr, GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
                 indices.data(), GL_STATIC_DRAW);

    // only read x,y,z; skip over the colour bytes thanks to the 16-byte stride
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, VERTEX_BYTES, (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

TextRenderer::~TextRenderer() {
    glDeleteBuffers(1, &m_ebo);
    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);
}

void TextRenderer::draw(float x, float y, string text) {
    int quads = stb_easy_font_print(x, y, text.data(), nullptr,
                                    m_buffer.data(), static_cast<int>(m_buffer.size()));
    if (quads == 0) return;

    // upload only the part we used
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, quads * 4 * VERTEX_BYTES, m_buffer.data());

    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, quads * 6, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}