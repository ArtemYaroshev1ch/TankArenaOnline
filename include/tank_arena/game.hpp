#pragma once

#include <array>
#include <vector>

namespace tank_arena
{
struct Vec2
{
    float x = 0.f;
    float y = 0.f;
};

enum class ObstacleKind : unsigned char
{
    Crate,
    Sandbags,
    Ruin,
    Bush
};

struct Obstacle
{
    ObstacleKind kind;
    Vec2 position;
    Vec2 size;
};

struct Tank
{
    Vec2 position;
    float bodyAngle = 0.f;
    float turretAngle = 0.f;
    float cooldown = 0.f;
    int health = 5;
    bool active = true;
};

struct Bullet
{
    Vec2 position;
    Vec2 velocity;
    unsigned char owner = 0;
    float age = 0.f;
};

struct Explosion
{
    Vec2 position;
    float age = 0.f;
    bool directHit = false;
};

struct Input
{
    float throttle = 0.f;
    float turn = 0.f;
    float aimAngle = 0.f;
    bool fire = false;
    bool restart = false;
};

struct World
{
    std::array<Tank, 2> tanks;
    std::vector<Bullet> bullets;
    std::vector<Explosion> explosions;
    std::array<int, 2> scores{};
    int players = 0;
    int winner = -1;
    bool gameOver = false;
};

const std::vector<Obstacle>& obstacles();
World createWorld();
void resetRound(World& world);
void updateWorld(World& world, const std::array<Input, 2>& inputs, float deltaTime);
}
