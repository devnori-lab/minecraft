#include "Block.h"
#include <iterator>   // std::size
using namespace std;

static const BlockInfo BLOCKS[] = {
    //  top side bottom
    {  0,  0,  0 },   // Air (never drawn)
    {  0,  1,  1 },   // Grass: grass on top, dirt sides (for now) and bottom
    {  1,  1,  1 },   // Dirt
    {  8,  8,  8 },   // Stone
    {  4,  4,  4 },   // Cobblestone
    {  2,  2,  2 },   // StoneBricks
    {  3,  3,  3 },   // MossyBricks
    {  6,  5,  6 },   // Log: rings on top/bottom, bark on the sides
    {  7,  7,  7 },   // Planks
    {  9,  9,  9 },   // Gravel
    { 10, 10, 10 },   // Sand
    { 14, 14, 14 },   // CoalOre
    { 13, 13, 13 },   // CopperOre
    { 12, 12, 12 },   // GoldOre
    { 11, 11, 11 },   // RedOre
    { 15, 15, 15 },   // Obsidian
};

// compile-time check: one row per BlockType
static_assert(size(BLOCKS) == static_cast<size_t>(BlockType::Count),
              "BLOCKS table must have exactly one entry per BlockType");

const BlockInfo& getBlockInfo(BlockType type) {
    return BLOCKS[static_cast<int>(type)];
}