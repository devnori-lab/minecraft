#include "World.h"
#include "Shader.h"
#include <stb/stb_perlin.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <vector>
#include <cmath>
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

void World::generateChunk(int cx, int cz) {
    auto chunk = make_unique<Chunk>(cx, cz);
    generateTerrain(*chunk);
    m_chunks[key(cx, cz)] = move(chunk);
}

bool World::hasAllNeighbours(int cx, int cz) const {
    return getChunk(cx + 1, cz) && getChunk(cx - 1, cz) &&
           getChunk(cx, cz + 1) && getChunk(cx, cz - 1);
}

void World::update(const glm::vec3& playerPos) {
    // which chunk is the player in?
    int pcx = floorDiv(static_cast<int>(floor(playerPos.x)), Chunk_Size);
    int pcz = floorDiv(static_cast<int>(floor(playerPos.z)), Chunk_Size);

    int meshDist   = renderDistance;       // draw these
    int genDist    = renderDistance + 1;   // data-only border ring
    int unloadDist = renderDistance + 2;   // buffer zone (hysteresis)

    // unload far chunks ....
    for (auto it = m_chunks.begin(); it != m_chunks.end(); ) {
        int dx = it->second->cx() - pcx;
        int dz = it->second->cz() - pcz;
        if (dx * dx + dz * dz > unloadDist * unloadDist) {
            it = m_chunks.erase(it);   // unique_ptr deletes the chunk → its destructor frees GL buffers
        } else {
            ++it;
        }
    }

    // find missing....
    struct Job { int cx, cz, dist2; };
    vector<Job> toGenerate, toMesh;

    for (int dx = -genDist; dx <= genDist; dx++) {
        for (int dz = -genDist; dz <= genDist; dz++) {
            int d2 = dx * dx + dz * dz;
            if (d2 > genDist * genDist) continue;      // circle, not square

            int cx = pcx + dx, cz = pcz + dz;
            Chunk* chunk = getChunk(cx, cz);

            if (!chunk) {
                toGenerate.push_back({cx, cz, d2});
            } else if (!chunk->isMeshed() && d2 <= meshDist * meshDist && hasAllNeighbours(cx, cz)) {
                toMesh.push_back({cx, cz, d2});
            }
        }
    }

    // nearest first
    auto nearer = [](const Job& a, const Job& b) { return a.dist2 < b.dist2; };
    sort(toGenerate.begin(), toGenerate.end(), nearer);
    sort(toMesh.begin(), toMesh.end(), nearer);

    // do a limited amount of work this frame...
    const int MAX_GEN_PER_FRAME  = 4;
    const int MAX_MESH_PER_FRAME = 4;

    for (int i = 0; i < (int)toGenerate.size() && i < MAX_GEN_PER_FRAME; i++) {
        generateChunk(toGenerate[i].cx, toGenerate[i].cz);
    }
    for (int i = 0; i < (int)toMesh.size() && i < MAX_MESH_PER_FRAME; i++) {
        getChunk(toMesh[i].cx, toMesh[i].cz)->buildMesh(*this);
    }
}

void World::draw(const Shader& shader) const {
    for (const auto& [k, chunk] : m_chunks) {
        if (!chunk->isMeshed()) continue;
        glm::vec3 offset(chunk->cx() * Chunk_Size, 0.0f, chunk->cz() * Chunk_Size);
        shader.setMat4("uModel", glm::translate(glm::mat4(1.0f), offset));
        chunk->draw();
    }
}