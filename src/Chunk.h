#pragma once 
#include <GL/glew.h>
#include "Block.h"

constexpr int Chunk_Size = 16;

class Chunk{
    public:
        Chunk();
        ~Chunk();
        Chunk(const Chunk&) = delete; //delete copy construction
        Chunk& operator = (const Chunk&) = delete; // delete copy assignment
        
        BlockType getBlock(int x, int y, int z) const;
        void setBlock(int x, int y, int z, BlockType type);
        
        void buildMesh();
        void draw() const;
    
    private:
        BlockType m_blocks[Chunk_Size * Chunk_Size * Chunk_Size] = {};   // {} = all Air (0)
        GLuint m_vao = 0, m_vbo = 0, m_ebo = 0;
        GLsizei m_indexCount = 0;
        static bool inBounds(int x, int y, int z);
        static int index(int x, int y, int z);

};