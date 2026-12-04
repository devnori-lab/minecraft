#pragma once
#include "Chunk.h"
#include <glm/glm.hpp>
#include <cstdint>
#include <memory>
#include <unordered_map>

class Shader;

struct RayHit {
    bool hit = false;
    glm::ivec3 block{0};    // the block that was hit
    glm::ivec3 normal{0};   // the face it was hit on
};

class World {
public:
    int renderDistance = 8;   // in chunks

    BlockType getBlock(int x, int y, int z) const;
    Chunk* getChunk(int cx, int cz) const;

    // load/mesh/unload chunks around the player... once per frame
    void update(const glm::vec3& playerPos);

    void draw(const Shader& shader) const;

    size_t chunkCount() const { return m_chunks.size(); };

    void setBlock(int x, int y, int z, BlockType type);
    RayHit raycast(const glm::vec3& origin, const glm::vec3& dir, float maxDist) const;
    bool isLoadedAt(float x, float z) const;

private:
    std::unordered_map<int64_t, std::unique_ptr<Chunk>> m_chunks;

    static int64_t key(int cx, int cz);
    static void generateTerrain(Chunk& chunk);

    void generateChunk(int cx, int cz);
    bool hasAllNeighbours(int cx, int cz) const;

    void remesh(int cx, int cz);
};