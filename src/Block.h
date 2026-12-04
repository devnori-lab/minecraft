#pragma once
#include <cstdint>


enum class BlockType : uint8_t {
    Air = 0,
    Grass,
    Dirt,
    Stone,
    Cobblestone,
    StoneBricks,
    MossyBricks,
    Log,
    Planks,
    Gravel,
    Sand,
    CoalOre,
    CopperOre,
    GoldOre,
    RedOre,
    Obsidian,
    Bedrock,
    Count   // number of types
};


// Which atlas tile each of faces uses.
struct BlockInfo {
    const char* name;
    int top, side, bottom;
};

const BlockInfo& getBlockInfo(BlockType type);

inline bool isSolid(BlockType type) {
    return type != BlockType::Air;
}
inline bool isBreakable(BlockType type) {
    return type != BlockType::Air && type != BlockType::Bedrock;
}