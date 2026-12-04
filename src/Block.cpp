#include "Block.h"
#include <iterator>   // std::size
using namespace std;

static const BlockInfo BLOCKS[] = {
    //  name            top side bottom
    { "Air",            0,  0,  0 },
    { "Grass",          0,  1,  1 },
    { "Dirt",           1,  1,  1 },
    { "Stone",          8,  8,  8 },
    { "Cobblestone",    4,  4,  4 },
    { "Stone Bricks",   2,  2,  2 },
    { "Mossy Bricks",   3,  3,  3 },
    { "Log",            6,  5,  6 },
    { "Planks",         7,  7,  7 },
    { "Gravel",         9,  9,  9 },
    { "Sand",          10, 10, 10 },
    { "Coal Ore",      14, 14, 14 },
    { "Copper Ore",    13, 13, 13 },
    { "Gold Ore",      12, 12, 12 },
    { "Red Ore",       11, 11, 11 },
    { "Obsidian",      15, 15, 15 },
    { "Bedrock",       16, 16, 16 },
};

// compile-time check: one row per BlockType
static_assert(size(BLOCKS) == static_cast<size_t>(BlockType::Count),
              "BLOCKS table must have exactly one entry per BlockType");

const BlockInfo& getBlockInfo(BlockType type) {
    return BLOCKS[static_cast<int>(type)];
}