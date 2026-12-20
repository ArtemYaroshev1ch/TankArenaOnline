#include "tank_arena/game.hpp"
#include "tank_arena/protocol.hpp"

#include <algorithm>
#include <array>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>

namespace
{
using tank_arena::Bullet;
using tank_arena::Explosion;
using tank_arena::Input;
using tank_arena::World;

constexpr float Tick = 0.05f;

World duelWorld()
{
    World world = tank_arena::createWorld();
    world.players = 2;
    return world;
}

World openLaneWorld()
{
    World world = duelWorld();
    world.tanks[0].position = {150.f, 580.f};
    world.tanks[0].bodyAngle = 90.f;
    world.tanks[0].turretAngle = 90.f;
    world.tanks[1].position = {700.f, 580.f};
    world.tanks[1].bodyAngle = 270.f;
    world.tanks[1].turretAngle = 270.f;
    return world;
}

void step(World& world, const std::array<Input, 2>& inputs, float deltaTime = Tick)
{
    tank_arena::updateWorld(world, inputs, deltaTime);
}

void winOpenLaneRound(World& world)
{
    std::array<Input, 2> inputs{};
    inputs[0].aimAngle = 90.f;
    inputs[0].fire = true;

    for (int tick = 0; tick < 400 && !world.gameOver; ++tick)
    {
        step(world, inputs);
    }
}
}

TEST_CASE("World starts with a valid arena", "[game]")
{
    const World world = tank_arena::createWorld();

    REQUIRE(tank_arena::obstacles().size() >= 8);
    for (const tank_arena::Obstacle& obstacle : tank_arena::obstacles())
    {
        REQUIRE(obstacle.size.x > 0.f);
        REQUIRE(obstacle.size.y > 0.f);
    }

    for (const tank_arena::Tank& tank : world.tanks)
    {
        REQUIRE(tank.health == 5);
        REQUIRE(tank.active);
        REQUIRE(tank.cooldown == Catch::Approx(0.f));
    }

    REQUIRE(world.players == 0);
    REQUIRE(world.winner == -1);
    REQUIRE_FALSE(world.gameOver);
    REQUIRE(world.bullets.empty());
    REQUIRE(world.explosions.empty());
    REQUIRE(world.scores[0] == 0);
    REQUIRE(world.scores[1] == 0);
    REQUIRE(world.tanks[0].position.x < world.tanks[1].position.x);
}

TEST_CASE("World does not simulate before two players have joined", "[game]")
{
    World world = tank_arena::createWorld();
    std::array<Input, 2> inputs{};
    inputs[0].throttle = 1.f;
    inputs[0].aimAngle = 90.f;
    inputs[0].fire = true;

    step(world, inputs);
    REQUIRE(world.tanks[0].position.x == Catch::Approx(150.f));
    REQUIRE(world.bullets.empty());

    world.players = 1;
    step(world, inputs);
    REQUIRE(world.tanks[0].position.x == Catch::Approx(150.f));
    REQUIRE(world.bullets.empty());
}

TEST_CASE("Tank hull rotates with turn input", "[game]")
{
    World world = duelWorld();
    std::array<Input, 2> inputs{};

    inputs[0].turn = 1.f;
    step(world, inputs);
    REQUIRE(world.tanks[0].bodyAngle == Catch::Approx(97.5f).margin(0.001f));
    REQUIRE(world.tanks[1].bodyAngle == Catch::Approx(270.f).margin(0.001f));

    inputs[0].turn = -1.f;
    step(world, inputs);
    REQUIRE(world.tanks[0].bodyAngle == Catch::Approx(90.f).margin(0.001f));

    inputs = {};
    inputs[0].turn = 1.f;
    step(world, inputs, 5.f);
    REQUIRE(world.tanks[0].bodyAngle == Catch::Approx(97.5f).margin(0.001f));
}

TEST_CASE("Tank movement follows hull heading and is speed limited", "[game]")
{
    World world = duelWorld();
    std::array<Input, 2> inputs{};

    inputs[0].throttle = 1.f;
    step(world, inputs);
    REQUIRE(world.tanks[0].position.x == Catch::Approx(150.f + 180.f * Tick).margin(0.01f));
    REQUIRE(world.tanks[0].position.y == Catch::Approx(350.f).margin(0.01f));

    inputs[0].throttle = -1.f;
    step(world, inputs);
    REQUIRE(world.tanks[0].position.x == Catch::Approx(159.f - 125.f * Tick).margin(0.01f));

    world = duelWorld();
    step(world, inputs, 5.f);
    REQUIRE(world.tanks[0].position.x == Catch::Approx(150.f - 125.f * Tick).margin(0.01f));
}

TEST_CASE("Tank cannot leave the arena", "[game]")
{
    World world = duelWorld();
    world.tanks[0].position = {95.f, 350.f};
    world.tanks[0].bodyAngle = 270.f;

    std::array<Input, 2> inputs{};
    inputs[0].throttle = 1.f;
    step(world, inputs);

    REQUIRE(world.tanks[0].position.x == Catch::Approx(95.f).margin(0.001f));
}

TEST_CASE("Tanks cannot drive through obstacles", "[game]")
{
    World world = duelWorld();
    world.tanks[0].position = {150.f, 230.f};
    world.tanks[0].bodyAngle = 0.f;

    std::array<Input, 2> inputs{};
    inputs[0].throttle = 1.f;

    for (int tick = 0; tick < 5; ++tick)
    {
        step(world, inputs);
    }

    REQUIRE(world.tanks[0].position.y == Catch::Approx(212.f).margin(0.01f));
    REQUIRE(world.tanks[0].position.y >= 176.f + 31.f);
}

TEST_CASE("Tanks cannot drive through each other", "[game]")
{
    World world = duelWorld();
    world.tanks[0].position = {150.f, 350.f};
    world.tanks[0].bodyAngle = 90.f;
    world.tanks[1].position = {200.f, 350.f};

    std::array<Input, 2> inputs{};
    inputs[0].throttle = 1.f;
    step(world, inputs);

    REQUIRE(world.tanks[0].position.x == Catch::Approx(150.f).margin(0.001f));
}

TEST_CASE("Turret follows aim input and normalizes angles", "[game]")
{
    World world = duelWorld();
    std::array<Input, 2> inputs{};

    inputs[0].aimAngle = -90.f;
    step(world, inputs);
    REQUIRE(world.tanks[0].turretAngle == Catch::Approx(270.f).margin(0.001f));

    inputs[0].aimAngle = 450.f;
    step(world, inputs);
    REQUIRE(world.tanks[0].turretAngle == Catch::Approx(90.f).margin(0.001f));
}

TEST_CASE("Firing spawns a bullet and respects cooldown", "[game]")
{
    World world = openLaneWorld();
    std::array<Input, 2> inputs{};
    inputs[0].aimAngle = 90.f;
    inputs[0].fire = true;

    step(world, inputs);

    REQUIRE(world.bullets.size() == 1);
    REQUIRE(world.bullets[0].owner == 0);
    REQUIRE(world.bullets[0].position.x == Catch::Approx(197.f + 570.f * Tick).margin(0.01f));
    REQUIRE(world.bullets[0].position.y == Catch::Approx(580.f).margin(0.01f));
    REQUIRE(world.bullets[0].velocity.x == Catch::Approx(570.f).margin(0.01f));
    REQUIRE(world.bullets[0].velocity.y == Catch::Approx(0.f).margin(0.01f));
    REQUIRE(world.tanks[0].cooldown == Catch::Approx(0.32f).margin(0.0001f));
    REQUIRE(world.explosions.size() == 1);
    REQUIRE(world.explosions[0].position.x == Catch::Approx(197.f).margin(0.01f));
    REQUIRE_FALSE(world.explosions[0].directHit);

    step(world, inputs);
    REQUIRE(world.bullets.size() == 1);
    REQUIRE(world.tanks[0].cooldown == Catch::Approx(0.27f).margin(0.0001f));

    for (int tick = 0; tick < 5; ++tick)
    {
        step(world, inputs);
    }
    REQUIRE(world.bullets.size() == 1);
    REQUIRE(world.tanks[0].cooldown == Catch::Approx(0.02f).margin(0.0001f));

    step(world, inputs);
    REQUIRE(world.tanks[0].cooldown == Catch::Approx(0.32f).margin(0.0001f));
    REQUIRE(world.bullets.size() == 2);
    REQUIRE(world.bullets[0].owner == 0);
    REQUIRE(world.bullets[0].position.x == Catch::Approx(197.f + 570.f * Tick * 8.f).margin(0.01f));
    REQUIRE(world.bullets[1].owner == 0);
    REQUIRE(world.bullets[1].position.x == Catch::Approx(197.f + 570.f * Tick).margin(0.01f));
}

TEST_CASE("Bullets damage the opposing tank", "[game]")
{
    World world = openLaneWorld();
    std::array<Input, 2> inputs{};
    inputs[0].aimAngle = 90.f;
    inputs[0].fire = true;

    step(world, inputs);
    REQUIRE(world.bullets.size() == 1);

    inputs[0].fire = false;
    int ticks = 0;
    while (!world.bullets.empty() && ticks < 100)
    {
        step(world, inputs);
        ++ticks;
    }

    REQUIRE(world.bullets.empty());
    REQUIRE(ticks < 100);
    REQUIRE(world.tanks[1].health == 4);
    REQUIRE(world.tanks[1].active);
    REQUIRE_FALSE(world.gameOver);
    REQUIRE(world.winner == -1);
    REQUIRE(world.scores[1] == 0);

    const bool hasDirectHit = std::any_of(
        world.explosions.begin(),
        world.explosions.end(),
        [](const Explosion& explosion) { return explosion.directHit; }
    );
    REQUIRE(hasDirectHit);
    REQUIRE(world.explosions.back().position.x == Catch::Approx(700.f).margin(0.01f));
    REQUIRE(world.explosions.back().position.y == Catch::Approx(580.f).margin(0.01f));
}

TEST_CASE("Obstacles stop bullets", "[game]")
{
    World world = duelWorld();
    std::array<Input, 2> inputs{};
    inputs[0].aimAngle = 90.f;
    inputs[0].fire = true;

    step(world, inputs);
    inputs[0].fire = false;

    int ticks = 0;
    while (!world.bullets.empty() && ticks < 60)
    {
        step(world, inputs);
        ++ticks;
    }

    REQUIRE(world.bullets.empty());
    REQUIRE(ticks < 60);
    REQUIRE(world.tanks[1].health == 5);
    REQUIRE(world.scores[0] == 0);
    REQUIRE_FALSE(world.gameOver);

    REQUIRE(world.explosions.size() >= 2);
    const auto impact = std::find_if(
        world.explosions.begin(),
        world.explosions.end(),
        [](const Explosion& explosion)
        {
            return !explosion.directHit
                && explosion.position.x >= 280.f
                && explosion.position.x <= 348.f
                && explosion.position.y >= 285.f
                && explosion.position.y <= 353.f;
        }
    );
    REQUIRE(impact != world.explosions.end());
    REQUIRE(impact->position.x == Catch::Approx(282.5f).margin(0.01f));
    REQUIRE(impact->position.y == Catch::Approx(350.f).margin(0.01f));
}

TEST_CASE("Destroying the enemy tank wins the round", "[game]")
{
    World world = openLaneWorld();
    winOpenLaneRound(world);

    REQUIRE(world.gameOver);
    REQUIRE(world.winner == 0);
    REQUIRE(world.scores[0] == 1);
    REQUIRE(world.scores[1] == 0);
    REQUIRE(world.tanks[1].health == 0);
    REQUIRE_FALSE(world.tanks[1].active);
    REQUIRE(world.tanks[0].health == 5);
    REQUIRE(world.tanks[0].active);
}

TEST_CASE("Restart is ignored while the round is running", "[game]")
{
    World world = duelWorld();
    std::array<Input, 2> inputs{};
    inputs[0].restart = true;
    inputs[0].throttle = 1.f;

    step(world, inputs);

    REQUIRE(world.tanks[0].position.x == Catch::Approx(159.f).margin(0.01f));
    REQUIRE_FALSE(world.gameOver);
}

TEST_CASE("Restart resets the round and keeps the score", "[game]")
{
    World world = openLaneWorld();
    winOpenLaneRound(world);
    REQUIRE(world.gameOver);
    REQUIRE(world.scores[0] == 1);

    std::array<Input, 2> inputs{};
    inputs[1].restart = true;
    step(world, inputs);

    REQUIRE_FALSE(world.gameOver);
    REQUIRE(world.winner == -1);
    REQUIRE(world.players == 2);
    REQUIRE(world.scores[0] == 1);
    REQUIRE(world.scores[1] == 0);
    REQUIRE(world.tanks[0].active);
    REQUIRE(world.tanks[1].active);
    REQUIRE(world.tanks[0].health == 5);
    REQUIRE(world.tanks[1].health == 5);
    REQUIRE(world.tanks[0].position.x == Catch::Approx(150.f).margin(0.01f));
    REQUIRE(world.tanks[0].position.y == Catch::Approx(350.f).margin(0.01f));
    REQUIRE(world.tanks[1].position.x == Catch::Approx(850.f).margin(0.01f));
    REQUIRE(world.tanks[1].position.y == Catch::Approx(350.f).margin(0.01f));
    REQUIRE(world.tanks[0].bodyAngle == Catch::Approx(90.f).margin(0.001f));
    REQUIRE(world.tanks[1].bodyAngle == Catch::Approx(270.f).margin(0.001f));
    REQUIRE(world.bullets.empty());
    REQUIRE(world.explosions.empty());
}

TEST_CASE("Explosions expire after their animation time", "[game]")
{
    World world = openLaneWorld();
    std::array<Input, 2> inputs{};
    inputs[0].aimAngle = 90.f;
    inputs[0].fire = true;

    step(world, inputs);
    REQUIRE(world.explosions.size() == 1);

    inputs[0].fire = false;
    for (int tick = 0; tick < 12; ++tick)
    {
        step(world, inputs);
    }
    REQUIRE(world.explosions.size() == 1);

    step(world, inputs);
    REQUIRE(world.explosions.empty());
}

TEST_CASE("Input packets round-trip through the protocol", "[protocol]")
{
    Input input;
    input.throttle = -1.f;
    input.turn = 1.f;
    input.aimAngle = 123.5f;
    input.fire = true;
    input.restart = true;

    sf::Packet packet = tank_arena::protocol::makeInput(0xDEADBEEFu, input);

    std::uint8_t type = 0;
    REQUIRE(static_cast<bool>(packet >> type));
    REQUIRE(type == tank_arena::protocol::PlayerInput);

    std::uint32_t token = 0;
    Input decoded;
    REQUIRE(tank_arena::protocol::readInputPayload(packet, token, decoded));

    REQUIRE(token == 0xDEADBEEFu);
    REQUIRE(decoded.throttle == Catch::Approx(-1.f));
    REQUIRE(decoded.turn == Catch::Approx(1.f));
    REQUIRE(decoded.aimAngle == Catch::Approx(123.5f));
    REQUIRE(decoded.fire);
    REQUIRE(decoded.restart);
}

TEST_CASE("Snapshot packets carry the world state", "[protocol]")
{
    World world = duelWorld();
    world.tanks[0].position = {321.f, 210.f};
    world.tanks[0].bodyAngle = 45.f;
    world.tanks[0].turretAngle = 30.f;
    world.tanks[0].health = 3;
    world.tanks[1].position = {640.f, 480.f};
    world.tanks[1].health = 0;
    world.tanks[1].active = false;
    world.bullets.push_back({{400.f, 500.f}, {-570.f, 0.f}, 1, 0.5f});
    world.explosions.push_back({{700.f, 580.f}, 0.25f, true});
    world.scores = {2, 1};
    world.winner = 0;
    world.gameOver = true;

    sf::Packet packet = tank_arena::protocol::makeSnapshot(1, world);

    std::uint8_t type = 0;
    REQUIRE(static_cast<bool>(packet >> type));
    REQUIRE(type == tank_arena::protocol::Snapshot);

    std::uint8_t playerId = 0;
    World decoded;
    REQUIRE(tank_arena::protocol::readSnapshotPayload(packet, playerId, decoded));

    REQUIRE(playerId == 1);
    REQUIRE(decoded.players == 2);
    REQUIRE(decoded.gameOver);
    REQUIRE(decoded.winner == 0);
    REQUIRE(decoded.scores[0] == 2);
    REQUIRE(decoded.scores[1] == 1);

    REQUIRE(decoded.tanks[0].position.x == Catch::Approx(321.f));
    REQUIRE(decoded.tanks[0].position.y == Catch::Approx(210.f));
    REQUIRE(decoded.tanks[0].bodyAngle == Catch::Approx(45.f));
    REQUIRE(decoded.tanks[0].turretAngle == Catch::Approx(30.f));
    REQUIRE(decoded.tanks[0].health == 3);
    REQUIRE(decoded.tanks[0].active);

    REQUIRE(decoded.tanks[1].position.x == Catch::Approx(640.f));
    REQUIRE(decoded.tanks[1].position.y == Catch::Approx(480.f));
    REQUIRE(decoded.tanks[1].health == 0);
    REQUIRE_FALSE(decoded.tanks[1].active);

    REQUIRE(decoded.bullets.size() == 1);
    REQUIRE(decoded.bullets[0].position.x == Catch::Approx(400.f));
    REQUIRE(decoded.bullets[0].position.y == Catch::Approx(500.f));
    REQUIRE(decoded.bullets[0].velocity.x == Catch::Approx(-570.f));
    REQUIRE(decoded.bullets[0].velocity.y == Catch::Approx(0.f));
    REQUIRE(decoded.bullets[0].owner == 1);

    REQUIRE(decoded.explosions.size() == 1);
    REQUIRE(decoded.explosions[0].position.x == Catch::Approx(700.f));
    REQUIRE(decoded.explosions[0].position.y == Catch::Approx(580.f));
    REQUIRE(decoded.explosions[0].age == Catch::Approx(0.25f));
    REQUIRE(decoded.explosions[0].directHit);
}

TEST_CASE("Malformed packets are rejected", "[protocol]")
{
    sf::Packet truncatedSnapshot;
    truncatedSnapshot << tank_arena::protocol::Snapshot << std::uint8_t(0);
    std::uint8_t playerId = 0;
    World decoded;
    REQUIRE_FALSE(tank_arena::protocol::readSnapshotPayload(truncatedSnapshot, playerId, decoded));

    sf::Packet truncatedInput;
    truncatedInput << tank_arena::protocol::PlayerInput << std::uint32_t(7);
    std::uint32_t token = 0;
    Input input;
    REQUIRE_FALSE(tank_arena::protocol::readInputPayload(truncatedInput, token, input));
}
