#pragma once
#include <glm/glm.hpp>
#include <vector>

class Shader;

// collects 2D quads (solid or atlas-textured) and draws them all in one call
class UIRenderer {
public:
    UIRenderer();
    ~UIRenderer();
    UIRenderer(const UIRenderer&) = delete;
    UIRenderer& operator=(const UIRenderer&) = delete;

    // all positions in pixels, (0,0) = top-left, y down
    void rect(float x, float y, float w, float h, const glm::vec4& color);
    void tile(float x, float y, float w, float h, int tile, const glm::vec4& tint = glm::vec4(1.0f));
    void border(float x, float y, float w, float h, float thickness, const glm::vec4& color);

    // draw everything queued since the last flush, then empty the queue
    void flush(Shader& shader, const glm::mat4& screen);

private:
    void quad(float x, float y, float w, float h,
              float u0, float v0, float u1, float v1, const glm::vec4& c);

    unsigned int m_vao = 0, m_vbo = 0;
    std::vector<float> m_verts;   // x y u v r g b a — 6 vertices per quad
};