#pragma once 
#include "Block.h"
#include "Chunk.h"
#include <cstdint>
#include <memory>
#include <unordered_map>

class Shader;

class World{
    public:
        BlockType getBlock(int x, int y, int z) const; 
        Chunk* getChunk(int cx, int cz) const;
        void generateArea(int radius);
        void draw(const Shader& shader) const;
    private:
        std::unordered_map<int64_t, std::unique_ptr<Chunk>> m_chunks;

        static int64_t key(int cx, int cz);
        static void generateTerrain(Chunk& chunk);
};
