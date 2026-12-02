#include "World.h"
#include "Shader.h"
#include <stb/stb_perlin.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
using namespace std;

// integer division that rounds DOWN (C++ '/' rounds toward zero)
static int floorDiv(int a, int b) {
    return (a >= 0) ? a / b : (a - b + 1) / b;
}

// remainder that is always 0..b-1 (C++ '%' can be negative)
static int floorMod(int a, int b) {
    return a - floorDiv(a, b) * b;
}

// pack (cx, cz) into one 64-bit number: cx in the high 32 bits, cz in the low 32
int64_t World::key(int cx, int cz) {
    return (static_cast<int64_t>(cx) << 32) | static_cast<uint32_t>(cz);
}

Chunk* World::getChunk(int cx, int cz) const {
    auto it = m_chunks.find(key(cx, cz));
    if (it == m_chunks.end()) return nullptr;
    return it->second.get();
}

BlockType World::getBlock(int x, int y, int z) const {
    Chunk* chunk = getChunk(floorDiv(x, Chunk_Size), floorDiv(z, Chunk_Size));
    if (!chunk) return BlockType::Air;
    return chunk->getBlock(floorMod(x, Chunk_Size), y, floorMod(z, Chunk_Size));
}

void World::generateTerrain(Chunk& chunk) {
    for (int x = 0; x < Chunk_Size; x++) {
        for (int z = 0; z < Chunk_Size; z++) {
            // world position of this column
            int wx = chunk.cx() * Chunk_Size + x;
            int wz = chunk.cz() * Chunk_Size + z;

            // smooth noise in roughly -1..1
            float n = stb_perlin_fbm_noise3(wx * 0.01f, 0.0f, wz * 0.01f,
                                            2.0f,   // lacunarity: each octave 2x more detailed
                                            0.5f,   // gain: each octave half as strong
                                            5);     // octaves
            int h = 24 + static_cast<int>(n * 16.0f);
            h = clamp(h, 1, Chunk_Height - 1);

            for (int y = 0; y < h; y++) {
                BlockType type;
                if (y == h - 1)      type = BlockType::Grass;
                else if (y >= h - 4) type = BlockType::Dirt;
                else                 type = BlockType::Stone;
                chunk.setBlock(x, y, z, type);
            }
        }
    }
}

void World::generateArea(int radius) {
    // pass 1: create and fill every chunk
    for (int cx = -radius; cx < radius; cx++) {
        for (int cz = -radius; cz < radius; cz++) {
            auto chunk = make_unique<Chunk>(cx, cz);
            generateTerrain(*chunk);
            m_chunks[key(cx, cz)] = move(chunk);
        }
    }
    // pass 2: mesh, now that every neighbour exists
    for (auto& [k, chunk] : m_chunks) {
        chunk->buildMesh(*this);
    }
}

void World::draw(const Shader& shader) const {
    for (const auto& [k, chunk] : m_chunks) {
        glm::vec3 offset(chunk->cx() * Chunk_Size, 0.0f, chunk->cz() * Chunk_Size);
        shader.setMat4("uModel", glm::translate(glm::mat4(1.0f), offset));
        chunk->draw();
    }
}