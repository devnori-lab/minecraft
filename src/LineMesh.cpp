#include "LineMesh.h"
using namespace std;

LineMesh::LineMesh(const vector<float>& points) {
    m_count = static_cast<GLsizei>(points.size() / 3);

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(float), points.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
}

LineMesh::~LineMesh() {
    glDeleteVertexArrays(1, &m_vao);
    glDeleteBuffers(1, &m_vbo);
}

void LineMesh::draw() const {
    glBindVertexArray(m_vao);
    glDrawArrays(GL_LINES, 0, m_count);   // every 2 points = 1 line
}