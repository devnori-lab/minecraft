#include "Chunk.h"
#include <vector>
#include "World.h"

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
// constexpr int ATLAS_TILES = 8;               
constexpr float TILE = 1.0f / ATLAS_TILES;     // one tile = 0.25 in UV space
constexpr int FACE_TOP = 4;                    // positions in the FACES table
constexpr int FACE_BOTTOM = 5;

Chunk::Chunk(int cx, int cz):m_cx(cx), m_cz(cz){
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
           y>=0 && y<Chunk_Height && 
           z>=0 && z<Chunk_Size;
}

BlockType Chunk::getNeighbour(const World& world, int x, int y, int z) const {
    if (y < 0) return BlockType::Bedrock;   // below the world counts as solid → no bottom faces
    if (inBounds(x, y, z)) return m_blocks[index(x, y, z)];   // fast path: inside this chunk
    return world.getBlock(m_cx * Chunk_Size + x, y, m_cz * Chunk_Size + z);
}

int Chunk::index(int x, int y, int z) {
    return x + z * Chunk_Size + y * Chunk_Size * Chunk_Size;
}
BlockType Chunk::getBlock(int x, int y, int z) const {
    if (!inBounds(x, y, z)) return BlockType::Air;
    return m_blocks[index(x, y, z)];
}

void Chunk::setBlock(int x, int y, int z, BlockType type) {
    if (!inBounds(x, y, z)) return;
    m_blocks[index(x, y, z)] = type;
}

void Chunk::buildMesh(const World& world){
    vector<float> vertices;
    vector<unsigned int> indeces;

    for(int y=0; y<Chunk_Height; y++){
        for(int z=0; z<Chunk_Size;z++){
            for(int x=0;x<Chunk_Size; x++){
                BlockType type = getBlock(x, y, z);
                if (!isSolid(type)) continue;
                const BlockInfo& info = getBlockInfo(type);

                for (int fi = 0; fi < 6; fi++) {
                    const Face& f = faces[fi];
                    if (isSolid(getBlock(x + f.dx, y + f.dy, z + f.dz))) continue;

                    // which atlas tile does this face use?
                    int tile = (fi == FACE_TOP)    ? info.top
                             : (fi == FACE_BOTTOM) ? info.bottom
                             :                       info.side;

                    // bottom-left UV of that tile (row 0 is the TOP of the image)
                    float u0 = (tile % ATLAS_TILES) * TILE;
                    float v0 = 1.0f - (tile / ATLAS_TILES + 1) * TILE;

                    unsigned int base = vertices.size() / 5;
                    for (int c = 0; c < 4; c++) {
                        vertices.push_back(x + f.corners[c][0]);
                        vertices.push_back(y + f.corners[c][1]);
                        vertices.push_back(z + f.corners[c][2]);
                        vertices.push_back(u0 + UVS[c][0] * TILE);   // 0..1 → u0..u0+TILE
                        vertices.push_back(v0 + UVS[c][1] * TILE);
                    }

                    indeces.push_back(base + 0);
                    indeces.push_back(base + 1);
                    indeces.push_back(base + 2);
                    indeces.push_back(base + 2);
                    indeces.push_back(base + 3);
                    indeces.push_back(base + 0);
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
    
    m_meshed = true;
}

void Chunk::draw() const{
    if(m_indexCount==0) return; // empty chunk
    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
}