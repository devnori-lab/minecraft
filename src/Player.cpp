#include "Player.h"
#include "World.h"
#include <algorithm>
#include <cmath>
using namespace std;

Player::Player(glm::vec3 startPos) : position(startPos) {}

glm::vec3 Player::eyePosition() const {
    return position + glm::vec3(0.0f, EYE_HEIGHT, 0.0f);
}

void Player::getBox(glm::vec3& boxMin, glm::vec3& boxMax) const {
    boxMin = position - glm::vec3(WIDTH / 2, 0.0f,   WIDTH / 2);
    boxMax = position + glm::vec3(WIDTH / 2, HEIGHT, WIDTH / 2);
}

bool Player::overlapsBlock(const glm::ivec3& b) const {
    glm::vec3 mn, mx;
    getBox(mn, mx);
    // two boxes overlap only if they overlap on ALL three axes
    return mn.x < b.x + 1 && mx.x > b.x &&
           mn.y < b.y + 1 && mx.y > b.y &&
           mn.z < b.z + 1 && mx.z > b.z;
}

void Player::moveAxis(const World& world, int axis, float amount) {
    // split big moves into small steps so we can't skip through a block
    int steps = static_cast<int>(ceil(fabs(amount) / 0.4f));
    if (steps == 0) return;
    float part = amount / steps;

    for (int s = 0; s < steps; s++) {
        position[axis] += part;

        glm::vec3 mn, mx;
        getBox(mn, mx);

        // every block the box overlaps
        for (int x = (int)floor(mn.x); x < (int)ceil(mx.x); x++)
        for (int y = (int)floor(mn.y); y < (int)ceil(mx.y); y++)
        for (int z = (int)floor(mn.z); z < (int)ceil(mx.z); z++) {
            if (!isSolid(world.getBlock(x, y, z))) continue;

            // collided: snap the box flush against this block's face, stop on this axis
            glm::ivec3 b(x, y, z);
            if (part > 0.0f) {
                // moving +: our max side touches the block's min side
                float extent = (axis == 1) ? HEIGHT : WIDTH / 2;
                position[axis] = b[axis] - extent;
            } else {
                // moving -: our min side touches the block's max side
                float extent = (axis == 1) ? 0.0f : WIDTH / 2;
                position[axis] = b[axis] + 1 + extent;
                if (axis == 1) onGround = true;   // landed on something
            }
            velocity[axis] = 0.0f;
            return;
        }
    }
}

void Player::update(const World& world, float forward, float right,
                    bool space, bool shift, float yaw, float dt) {
    // ---- horizontal: same flat directions as Camera::move ----
    float y = glm::radians(yaw);
    glm::vec3 flatFront(cos(y), 0.0f, sin(y));
    glm::vec3 flatRight(-sin(y), 0.0f, cos(y));

    glm::vec3 wish = flatFront * forward + flatRight * right;
    if (glm::length(wish) > 0.0f) wish = glm::normalize(wish);

    float speed = flying ? flySpeed : walkSpeed;
    velocity.x = wish.x * speed;
    velocity.z = wish.z * speed;

    // ---- vertical ----
    if (flying) {
        velocity.y = 0.0f;
        if (space) velocity.y += flySpeed;
        if (shift) velocity.y -= flySpeed;
    } else {
        velocity.y -= gravity * dt;
        velocity.y = max(velocity.y, -78.0f);                  // terminal velocity
        if (space && onGround) {
            velocity.y = sqrt(2.0f * gravity * jumpHeight);    // v² = 2gh
        }
    }

    // ---- move + collide, one axis at a time ----
    onGround = false;   // moveAxis sets it back to true if the player land
    moveAxis(world, 1, velocity.y * dt);
    moveAxis(world, 0, velocity.x * dt);
    moveAxis(world, 2, velocity.z * dt);
}