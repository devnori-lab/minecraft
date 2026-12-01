#pragma once 
#include <GL/glew.h>
#include <cstdint>

constexpr int Chunk_Size = 16;

class Chunk{
    public:
        Chunk();
        ~Chunk();
        Chunk(const Chunk&) = delete; //delete copy construction
        Chunk& operator = (const Chunk&) = delete; // delete copy assignment
        
        uint8_t getBlock(int x, int y, int z) const;
        void setBlock(int x, int y, int z, uint8_t type);

        void buildMesh();
        void draw() const;
    
    private:
        uint8_t m_blocks[Chunk_Size*Chunk_Size*Chunk_Size]={};
        GLuint m_vao = 0, m_vbo = 0, m_ebo = 0;
        GLsizei m_indexCount = 0;
        static bool inBounds(int x, int y, int z);
        static int index(int x, int y, int z);

};