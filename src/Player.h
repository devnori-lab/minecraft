#pragma once
#include <glm/glm.hpp>

class World;

class Player {
public:
    // collision box size in blocks (player sizes)
    static constexpr float WIDTH      = 0.6f;
    static constexpr float HEIGHT     = 1.8f;
    static constexpr float EYE_HEIGHT = 1.62f;

    glm::vec3 position;            // centre of the FEET
    glm::vec3 velocity{0.0f};      // blocks per second
    bool onGround = false;
    bool flying   = false;

    float walkSpeed  = 4.3f;       // blocks per second
    float flySpeed   = 11.0f;
    float gravity    = 32.0f;      // blocks per second square
    float jumpHeight = 1.25f;      // blocks

    explicit Player(glm::vec3 startPos);

    // forward/right are -1, 0 or 1; space/shift = keys held; yaw from the camera (degrees)
    void update(const World& world, float forward, float right,
                bool space, bool shift, float yaw, float dt);

    glm::vec3 eyePosition() const;

    // does the player's box overlap this block? (to stop placing blocks inside yourself)
    bool overlapsBlock(const glm::ivec3& block) const;

private:
    void getBox(glm::vec3& boxMin, glm::vec3& boxMax) const;
    void moveAxis(const World& world, int axis, float amount);
};