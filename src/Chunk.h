#pragma once 
#include <GL/glew.h>
#include "Block.h"

constexpr int Chunk_Size = 16;
constexpr int Chunk_Height = 64;

class World;

class Chunk{
    public:
        Chunk(int cx,int cz);
        ~Chunk();
        Chunk(const Chunk&) = delete; //delete copy construction
        Chunk& operator = (const Chunk&) = delete; // delete copy assignment
        

        int cx() const { return m_cx; }
        int cz() const { return m_cz; }

        BlockType getBlock(int x, int y, int z) const;
        void setBlock(int x, int y, int z, BlockType type);
        
        void buildMesh(const World& world);
        void draw() const;
        bool isMeshed() const { return m_meshed; }

    private:
        int m_cx, m_cz;

        BlockType m_blocks[Chunk_Size * Chunk_Height* Chunk_Size] = {};   // {} = all Air (0)
        GLuint m_vao = 0, m_vbo = 0, m_ebo = 0;
        GLsizei m_indexCount = 0;

        BlockType getNeighbour(const World& world, int x, int y, int z) const;

        
        static bool inBounds(int x, int y, int z);
        static int index(int x, int y, int z);
        bool m_meshed = false;

};