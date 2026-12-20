#pragma once

#include "tank_arena/game.hpp"

#include <algorithm>
#include <cstdint>
#include <utility>
#include <SFML/Network.hpp>

namespace tank_arena::protocol
{
inline constexpr std::uint8_t Join = 1;
inline constexpr std::uint8_t Welcome = 2;
inline constexpr std::uint8_t PlayerInput = 3;
inline constexpr std::uint8_t Snapshot = 4;
inline constexpr std::uint8_t Full = 5;

inline sf::Packet makeJoin(std::uint32_t token)
{
    sf::Packet packet;
    packet << Join << token;
    return packet;
}

inline sf::Packet makeWelcome(std::uint8_t playerId)
{
    sf::Packet packet;
    packet << Welcome << playerId;
    return packet;
}

inline sf::Packet makeFull()
{
    sf::Packet packet;
    packet << Full;
    return packet;
}

inline sf::Packet makeInput(std::uint32_t token, const Input& input)
{
    sf::Packet packet;
    packet << PlayerInput
           << token
           << static_cast<std::int8_t>(input.throttle)
           << static_cast<std::int8_t>(input.turn)
           << input.aimAngle
           << static_cast<std::uint8_t>(input.fire)
           << static_cast<std::uint8_t>(input.restart);
    return packet;
}

inline sf::Packet makeSnapshot(std::uint8_t playerId, const World& world)
{
    sf::Packet packet;
    packet << Snapshot
           << playerId
           << static_cast<std::uint8_t>(world.players)
           << static_cast<std::uint8_t>(world.gameOver)
           << static_cast<std::int8_t>(world.winner)
           << static_cast<std::uint16_t>(world.scores[0])
           << static_cast<std::uint16_t>(world.scores[1]);

    for (const Tank& tank : world.tanks)
    {
        packet << tank.position.x
               << tank.position.y
               << tank.bodyAngle
               << tank.turretAngle
               << static_cast<std::int8_t>(tank.health)
               << static_cast<std::uint8_t>(tank.active);
    }

    const auto bulletCount = static_cast<std::uint8_t>(
        std::min<std::size_t>(world.bullets.size(), 48)
    );
    packet << bulletCount;

    for (std::size_t index = 0; index < bulletCount; ++index)
    {
        const Bullet& bullet = world.bullets[index];
        packet << bullet.position.x
               << bullet.position.y
               << bullet.velocity.x
               << bullet.velocity.y
               << static_cast<std::uint8_t>(bullet.owner);
    }

    const auto explosionCount = static_cast<std::uint8_t>(
        std::min<std::size_t>(world.explosions.size(), 24)
    );
    packet << explosionCount;

    for (std::size_t index = 0; index < explosionCount; ++index)
    {
        const Explosion& explosion = world.explosions[index];
        packet << explosion.position.x
               << explosion.position.y
               << explosion.age
               << static_cast<std::uint8_t>(explosion.directHit);
    }

    return packet;
}

inline bool readInputPayload(sf::Packet& packet, std::uint32_t& token, Input& input)
{
    std::int8_t throttle = 0;
    std::int8_t turn = 0;
    std::uint8_t fire = 0;
    std::uint8_t restart = 0;

    if (!(packet >> token >> throttle >> turn >> input.aimAngle >> fire >> restart))
    {
        return false;
    }

    input.throttle = static_cast<float>(throttle);
    input.turn = static_cast<float>(turn);
    input.fire = fire != 0;
    input.restart = restart != 0;
    return true;
}

inline bool readSnapshotPayload(
    sf::Packet& packet,
    std::uint8_t& playerId,
    World& world
)
{
    std::uint8_t players = 0;
    std::uint8_t gameOver = 0;
    std::int8_t winner = -1;
    std::uint16_t score0 = 0;
    std::uint16_t score1 = 0;

    if (!(packet >> playerId >> players >> gameOver >> winner >> score0 >> score1))
    {
        return false;
    }

    World nextWorld = createWorld();
    nextWorld.players = players;
    nextWorld.gameOver = gameOver != 0;
    nextWorld.winner = winner;
    nextWorld.scores = {score0, score1};

    for (Tank& tank : nextWorld.tanks)
    {
        std::int8_t health = 0;
        std::uint8_t active = 0;

        if (!(packet >> tank.position.x
                     >> tank.position.y
                     >> tank.bodyAngle
                     >> tank.turretAngle
                     >> health
                     >> active))
        {
            return false;
        }

        tank.health = health;
        tank.active = active != 0;
    }

    std::uint8_t bulletCount = 0;
    if (!(packet >> bulletCount) || bulletCount > 48)
    {
        return false;
    }

    nextWorld.bullets.reserve(bulletCount);
    for (std::uint8_t index = 0; index < bulletCount; ++index)
    {
        Bullet bullet;
        std::uint8_t owner = 0;

        if (!(packet >> bullet.position.x
                     >> bullet.position.y
                     >> bullet.velocity.x
                     >> bullet.velocity.y
                     >> owner))
        {
            return false;
        }

        bullet.owner = owner;
        nextWorld.bullets.push_back(bullet);
    }

    std::uint8_t explosionCount = 0;
    if (!(packet >> explosionCount) || explosionCount > 24)
    {
        return false;
    }

    nextWorld.explosions.reserve(explosionCount);
    for (std::uint8_t index = 0; index < explosionCount; ++index)
    {
        Explosion explosion;
        std::uint8_t directHit = 0;

        if (!(packet >> explosion.position.x
                     >> explosion.position.y
                     >> explosion.age
                     >> directHit))
        {
            return false;
        }

        explosion.directHit = directHit != 0;
        nextWorld.explosions.push_back(explosion);
    }

    world = std::move(nextWorld);
    return true;
}
}
