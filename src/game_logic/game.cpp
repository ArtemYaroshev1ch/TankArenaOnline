#include "tank_arena/game.hpp"

#include <algorithm>
#include <cmath>

namespace tank_arena
{
namespace
{
constexpr float Pi = 3.14159265358979323846f;
constexpr float TankRadius = 31.f;

Vec2 directionFromAngle(float angle)
{
    const float radians = angle * Pi / 180.f;
    return {std::sin(radians), -std::cos(radians)};
}

float normalizeAngle(float angle)
{
    while (angle < 0.f)
    {
        angle += 360.f;
    }

    while (angle >= 360.f)
    {
        angle -= 360.f;
    }

    return angle;
}

bool overlapsObstacle(Vec2 center, const Obstacle& obstacle, float radius)
{
    const float closestX = std::clamp(
        center.x,
        obstacle.position.x,
        obstacle.position.x + obstacle.size.x
    );
    const float closestY = std::clamp(
        center.y,
        obstacle.position.y,
        obstacle.position.y + obstacle.size.y
    );
    const float dx = center.x - closestX;
    const float dy = center.y - closestY;

    return dx * dx + dy * dy < radius * radius;
}

bool blocked(Vec2 position, const World& world, int tankIndex)
{
    if (position.x < 92.f || position.x > 908.f || position.y < 92.f || position.y > 608.f)
    {
        return true;
    }

    for (const Obstacle& obstacle : obstacles())
    {
        if (overlapsObstacle(position, obstacle, TankRadius))
        {
            return true;
        }
    }

    const Tank& otherTank = world.tanks[1 - tankIndex];
    if (otherTank.active)
    {
        const float dx = position.x - otherTank.position.x;
        const float dy = position.y - otherTank.position.y;
        if (dx * dx + dy * dy < 60.f * 60.f)
        {
            return true;
        }
    }

    return false;
}

bool pointInObstacle(Vec2 point, const Obstacle& obstacle)
{
    return point.x >= obstacle.position.x
        && point.x <= obstacle.position.x + obstacle.size.x
        && point.y >= obstacle.position.y
        && point.y <= obstacle.position.y + obstacle.size.y;
}

void addExplosion(World& world, Vec2 position, bool directHit)
{
    if (world.explosions.size() >= 24)
    {
        world.explosions.erase(world.explosions.begin());
    }

    world.explosions.push_back({position, 0.f, directHit});
}
}

const std::vector<Obstacle>& obstacles()
{
    static const std::vector<Obstacle> map = {
        {ObstacleKind::Sandbags, {130.f, 122.f}, {150.f, 54.f}},
        {ObstacleKind::Crate, {364.f, 128.f}, {70.f, 70.f}},
        {ObstacleKind::Bush, {650.f, 112.f}, {100.f, 72.f}},
        {ObstacleKind::Ruin, {774.f, 180.f}, {122.f, 66.f}},
        {ObstacleKind::Crate, {280.f, 285.f}, {68.f, 68.f}},
        {ObstacleKind::Sandbags, {410.f, 320.f}, {160.f, 54.f}},
        {ObstacleKind::Bush, {170.f, 464.f}, {100.f, 72.f}},
        {ObstacleKind::Ruin, {430.f, 486.f}, {122.f, 66.f}},
        {ObstacleKind::Crate, {770.f, 455.f}, {68.f, 68.f}},
        {ObstacleKind::Sandbags, {655.f, 350.f}, {150.f, 54.f}}
    };

    return map;
}

World createWorld()
{
    World world;
    world.tanks[0].position = {150.f, 350.f};
    world.tanks[1].position = {850.f, 350.f};
    world.tanks[0].bodyAngle = 90.f;
    world.tanks[1].bodyAngle = 270.f;
    world.tanks[0].turretAngle = 90.f;
    world.tanks[1].turretAngle = 270.f;
    return world;
}

void resetRound(World& world)
{
    const std::array<int, 2> scores = world.scores;
    const int players = world.players;
    world = createWorld();
    world.scores = scores;
    world.players = players;
}

void updateWorld(World& world, const std::array<Input, 2>& inputs, float deltaTime)
{
    const float dt = std::clamp(deltaTime, 0.f, 0.05f);

    for (Explosion& explosion : world.explosions)
    {
        explosion.age += dt;
    }

    world.explosions.erase(
        std::remove_if(
            world.explosions.begin(),
            world.explosions.end(),
            [](const Explosion& explosion) { return explosion.age > 0.62f; }
        ),
        world.explosions.end()
    );

    if (world.gameOver)
    {
        if (inputs[0].restart || inputs[1].restart)
        {
            resetRound(world);
        }
        return;
    }

    if (world.players < 2)
    {
        return;
    }

    for (int index = 0; index < 2; ++index)
    {
        Tank& tank = world.tanks[index];
        const Input& input = inputs[index];

        if (!tank.active)
        {
            continue;
        }

        tank.cooldown = std::max(0.f, tank.cooldown - dt);
        tank.turretAngle = normalizeAngle(input.aimAngle);
        tank.bodyAngle = normalizeAngle(tank.bodyAngle + input.turn * 150.f * dt);

        if (input.throttle != 0.f)
        {
            const Vec2 forward = directionFromAngle(tank.bodyAngle);
            const float speed = input.throttle > 0.f ? 180.f : 125.f;
            const float distance = speed * input.throttle * dt;
            const Vec2 step{forward.x * distance, forward.y * distance};
            const Vec2 nextX{tank.position.x + step.x, tank.position.y};
            const Vec2 nextY{tank.position.x, tank.position.y + step.y};

            if (!blocked(nextX, world, index))
            {
                tank.position.x = nextX.x;
            }

            if (!blocked(nextY, world, index))
            {
                tank.position.y = nextY.y;
            }
        }

        if (input.fire && tank.cooldown <= 0.f && world.bullets.size() < 48)
        {
            const Vec2 direction = directionFromAngle(tank.turretAngle);
            const Vec2 muzzlePosition{
                tank.position.x + direction.x * 47.f,
                tank.position.y + direction.y * 47.f
            };
            world.bullets.push_back({
                muzzlePosition,
                {direction.x * 570.f, direction.y * 570.f},
                static_cast<unsigned char>(index),
                0.f
            });
            addExplosion(world, muzzlePosition, false);
            tank.cooldown = 0.32f;
        }
    }

    for (std::size_t index = 0; index < world.bullets.size();)
    {
        Bullet& bullet = world.bullets[index];
        bullet.position.x += bullet.velocity.x * dt;
        bullet.position.y += bullet.velocity.y * dt;
        bullet.age += dt;

        bool removeBullet = bullet.age > 2.f
            || bullet.position.x < 60.f
            || bullet.position.x > 940.f
            || bullet.position.y < 60.f
            || bullet.position.y > 640.f;

        if (!removeBullet)
        {
            for (const Obstacle& obstacle : obstacles())
            {
                if (pointInObstacle(bullet.position, obstacle))
                {
                    addExplosion(world, bullet.position, false);
                    removeBullet = true;
                    break;
                }
            }
        }

        if (!removeBullet)
        {
            const int targetIndex = 1 - bullet.owner;
            Tank& target = world.tanks[targetIndex];

            if (target.active)
            {
                const float dx = bullet.position.x - target.position.x;
                const float dy = bullet.position.y - target.position.y;

                if (dx * dx + dy * dy < 34.f * 34.f)
                {
                    --target.health;
                    addExplosion(world, target.position, true);
                    removeBullet = true;

                    if (target.health <= 0)
                    {
                        target.active = false;
                        world.gameOver = true;
                        world.winner = bullet.owner;
                        ++world.scores[bullet.owner];
                    }
                }
            }
        }

        if (removeBullet)
        {
            world.bullets.erase(world.bullets.begin() + index);
        }
        else
        {
            ++index;
        }
    }
}
}
