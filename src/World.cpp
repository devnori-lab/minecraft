#include "World.h"
#include "Shader.h"
#include <stb/stb_perlin.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <vector>
#include <cmath>
#include <limits>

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
// scramble a position into a "random-looking" number that is ALWAYS the same for the same input
static uint32_t hash3(int x, int y, int z) {
    uint32_t h = static_cast<uint32_t>(x) * 73856093u
               ^ static_cast<uint32_t>(y) * 19349663u
               ^ static_cast<uint32_t>(z) * 83492791u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return h;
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
                // bedrock: y=0 always; y=1..3 with chance 3/4, 2/4, 1/4
                if (y == 0 || (y <= 3 && hash3(wx, y, wz) % 4 < static_cast<uint32_t>(4 - y)))
                    type = BlockType::Bedrock;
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

void World::remesh(int cx, int cz) {
    Chunk* chunk = getChunk(cx, cz);
    // only chunks that already have a mesh; unmeshed ones get meshed by update() with fresh data anyway
    if (chunk && chunk->isMeshed()) {
        chunk->buildMesh(*this);
    }
}

void World::setBlock(int x, int y, int z, BlockType type) {
    int cx = floorDiv(x, Chunk_Size);
    int cz = floorDiv(z, Chunk_Size);
    Chunk* chunk = getChunk(cx, cz);
    if (!chunk) return;

    int lx = floorMod(x, Chunk_Size);
    int lz = floorMod(z, Chunk_Size);
    chunk->setBlock(lx, y, lz, type);

    remesh(cx, cz);

    // on a border? the neighbour's mesh shows (or hides) a face against this block too
    if (lx == 0)              remesh(cx - 1, cz);
    if (lx == Chunk_Size - 1) remesh(cx + 1, cz);
    if (lz == 0)              remesh(cx, cz - 1);
    if (lz == Chunk_Size - 1) remesh(cx, cz + 1);
}

RayHit World::raycast(const glm::vec3& origin, const glm::vec3& dir, float maxDist) const {
    RayHit result;
    const float INF = numeric_limits<float>::infinity();

    glm::ivec3 pos = glm::ivec3(glm::floor(origin));   // block the ray starts in
    glm::ivec3 step(0);
    glm::vec3 tMax(INF), tDelta(INF);

    for (int i = 0; i < 3; i++) {   // i = 0,1,2 → x,y,z
        if (dir[i] > 0.0f) {
            step[i]   = 1;
            tDelta[i] = 1.0f / dir[i];
            tMax[i]   = (pos[i] + 1 - origin[i]) / dir[i];   // distance to the next line above
        } else if (dir[i] < 0.0f) {
            step[i]   = -1;
            tDelta[i] = -1.0f / dir[i];
            tMax[i]   = (origin[i] - pos[i]) / -dir[i];      // distance to the next line below
        }
        // dir[i] == 0: never crosses a line on this axis, stays INF
    }

    glm::ivec3 normal(0);
    float t = 0.0f;

    while (t <= maxDist) {
        if (isSolid(getBlock(pos.x, pos.y, pos.z))) {
            result.hit = true;
            result.block = pos;
            result.normal = normal;
            return result;
        }

        // step across whichever grid line is closest along the ray
        int axis;
        if (tMax.x < tMax.y && tMax.x < tMax.z) axis = 0;
        else if (tMax.y < tMax.z)               axis = 1;
        else                                    axis = 2;

        pos[axis] += step[axis];
        t = tMax[axis];
        tMax[axis] += tDelta[axis];

        normal = glm::ivec3(0);
        normal[axis] = -step[axis];   // moved +x → entered through the -x face
    }
    return result;   // hit == false
}

bool World::isLoadedAt(float x, float z) const {
    Chunk* chunk = getChunk(floorDiv(static_cast<int>(floor(x)), Chunk_Size),
                            floorDiv(static_cast<int>(floor(z)), Chunk_Size));
    return chunk && chunk->isMeshed();
}