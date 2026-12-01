#include "Chunk.h"
#include <cstddef>
#include <cstdint>
#include <vector>
using namespace std;

struct Face{
    int dx, dy, dz;
    float corners[4][3];
};

static const Face faces[6]={
    { 0,  0,  1, {{0,0,1}, {1,0,1}, {1,1,1}, {0,1,1}} },   // front  (+z)
    { 0,  0, -1, {{1,0,0}, {0,0,0}, {0,1,0}, {1,1,0}} },   // back   (-z)
    {-1,  0,  0, {{0,0,0}, {0,0,1}, {0,1,1}, {0,1,0}} },   // left   (-x)
    { 1,  0,  0, {{1,0,1}, {1,0,0}, {1,1,0}, {1,1,1}} },   // right  (+x)
    { 0,  1,  0, {{0,1,1}, {1,1,1}, {1,1,0}, {0,1,0}} },   // top    (+y)
    { 0, -1,  0, {{0,0,0}, {1,0,0}, {1,0,1}, {0,0,1}} },   // bottom (-y)

};

static const float UVS[4][2]={{0,0},{1,0},{1,1},{0,1}};

Chunk::Chunk(){
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1,&m_vbo);
    glGenBuffers(1,&m_ebo);
}
Chunk::~Chunk(){
    glDeleteVertexArrays(1, &m_vao);
    glDeleteBuffers(1,&m_vbo);
    glDeleteBuffers(1,&m_ebo);
}

bool Chunk::inBounds(int x, int y, int z){
    return x>=0 && x<Chunk_Size && 
           y>=0 && y<Chunk_Size && 
           z>=0 && z<Chunk_Size;
}


int Chunk::index(int x, int y, int z) {
    return x + z * Chunk_Size + y * Chunk_Size * Chunk_Size;
}
uint8_t Chunk::getBlock(int x, int y, int z) const{
    if(!inBounds(x, y, z)) return 0;
    return m_blocks[index(x,y,z)];
}

void Chunk::setBlock(int x, int y, int z, uint8_t type){
    if(!inBounds(x, y, z)) return;
    m_blocks[index(x,y,z)] = type;
}

void Chunk::buildMesh(){
    vector<float> vertices;
    vector<unsigned int> indeces;

    for(int y=0; y<Chunk_Size; y++){
        for(int z=0; z<Chunk_Size;z++){
            for(int x=0;x<Chunk_Size; x++){
                if(getBlock(x, y, z) == 0) continue;
                for(const Face& f:faces){
                    if(getBlock(x+f.dx,y+f.dy,z+f.dz)!=0) continue;
                    unsigned int base = vertices.size()/5;
                    for (int c=0;c<4;c++){
                        vertices.push_back(x+f.corners[c][0]);
                        vertices.push_back(y+f.corners[c][1]);
                        vertices.push_back(z+f.corners[c][2]);
                        vertices.push_back(UVS[c][0]);
                        vertices.push_back(UVS[c][1]);
                    }
                    indeces.push_back(base+0);
                    indeces.push_back(base+1);
                    indeces.push_back(base+2);
                    indeces.push_back(base+2);
                    indeces.push_back(base+3);
                    indeces.push_back(base+0);
                }
            }
        }
    }
    m_indexCount = static_cast<GLsizei>(indeces.size()); // glsizei only thing (32 bit)

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size()*sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indeces.size()*sizeof(unsigned int), indeces.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0,3,GL_FLOAT, GL_FALSE, 5*sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,2,GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)(3*sizeof(float))); // 1 cauz UV attribute overwrites the position
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void Chunk::draw() const{
    if(m_indexCount==0) return; // empty chunk
    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
}