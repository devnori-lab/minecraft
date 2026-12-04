#pragma once
#include <string>
#include <vector>

// draws text with stb_easy_font: letters made of plain rectangles, no texture needed
class TextRenderer {
public:
    TextRenderer();
    ~TextRenderer();
    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    // (x, y) = top-left in font units, y goes DOWN; '\n' starts a new line
    void draw(float x, float y, std::string text);

private:
    static constexpr unsigned int MAX_QUADS = 4000;
    unsigned int m_vao = 0, m_vbo = 0, m_ebo = 0;
    std::vector<char> m_buffer;   // stb_easy_font writes its vertices here
};