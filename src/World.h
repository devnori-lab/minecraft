#pragma once
#include "Chunk.h"
#include <glm/glm.hpp>
#include <cstdint>
#include <memory>
#include <unordered_map>

class Shader;

class World {
public:
    int renderDistance = 8;   // in chunks

    BlockType getBlock(int x, int y, int z) const;
    Chunk* getChunk(int cx, int cz) const;

    // load/mesh/unload chunks around the player... once per frame
    void update(const glm::vec3& playerPos);

    void draw(const Shader& shader) const;

    size_t chunkCount() const { return m_chunks.size(); }

private:
    std::unordered_map<int64_t, std::unique_ptr<Chunk>> m_chunks;

    static int64_t key(int cx, int cz);
    static void generateTerrain(Chunk& chunk);

    void generateChunk(int cx, int cz);
    bool hasAllNeighbours(int cx, int cz) const;
};