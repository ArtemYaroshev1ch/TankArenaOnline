#include "tank_arena/game.hpp"
#include "tank_arena/protocol.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <thread>

namespace
{
using Clock = std::chrono::steady_clock;

struct Peer
{
    bool active = false;
    std::uint32_t token = 0;
    std::optional<sf::IpAddress> address;
    unsigned short port = 0;
    Clock::time_point lastSeen{};
};

unsigned short serverPort()
{
    const char* value = std::getenv("TANK_SERVER_PORT");
    if (value == nullptr)
    {
        return 53000;
    }

    const long parsed = std::strtol(value, nullptr, 10);
    if (parsed < 1 || parsed > 65535)
    {
        return 53000;
    }

    return static_cast<unsigned short>(parsed);
}

int findPeer(
    const std::array<Peer, 2>& peers,
    std::uint32_t token,
    const std::optional<sf::IpAddress>& address,
    unsigned short port
)
{
    for (int index = 0; index < 2; ++index)
    {
        if (
            peers[index].active
            && peers[index].token == token
            && peers[index].address == address
            && peers[index].port == port
        )
        {
            return index;
        }
    }

    return -1;
}
}

int main()
{
    const unsigned short port = serverPort();
    sf::UdpSocket socket;

    if (socket.bind(port) != sf::Socket::Status::Done)
    {
        std::cerr << "Could not bind UDP port " << port << '\n';
        return 1;
    }

    socket.setBlocking(false);

    std::array<Peer, 2> peers{};
    std::array<tank_arena::Input, 2> inputs{};
    tank_arena::World world = tank_arena::createWorld();
    auto previousTick = Clock::now();
    auto previousSnapshot = Clock::now();

    std::cout << "Tank Arena server is listening on UDP port " << port << '\n';

    while (true)
    {
        const auto now = Clock::now();

        for (int index = 0; index < 2; ++index)
        {
            if (peers[index].active && now - peers[index].lastSeen > std::chrono::seconds(8))
            {
                peers[index] = Peer{};
                inputs[index] = tank_arena::Input{};
                std::cout << "Player " << index + 1 << " timed out\n";
            }
        }

        while (true)
        {
            sf::Packet packet;
            std::optional<sf::IpAddress> sender;
            unsigned short senderPort = 0;

            const sf::Socket::Status status = socket.receive(packet, sender, senderPort);
            if (status != sf::Socket::Status::Done)
            {
                break;
            }

            std::uint8_t type = 0;
            if (!(packet >> type) || !sender)
            {
                continue;
            }

            if (type == tank_arena::protocol::Join)
            {
                std::uint32_t token = 0;
                if (!(packet >> token) || token == 0)
                {
                    continue;
                }

                int playerId = -1;
                for (int index = 0; index < 2; ++index)
                {
                    if (peers[index].active && peers[index].token == token)
                    {
                        playerId = index;
                        break;
                    }
                }

                if (playerId == -1)
                {
                    for (int index = 0; index < 2; ++index)
                    {
                        if (!peers[index].active)
                        {
                            playerId = index;
                            break;
                        }
                    }
                }

                if (playerId == -1)
                {
                    sf::Packet fullPacket = tank_arena::protocol::makeFull();
                    static_cast<void>(socket.send(fullPacket, *sender, senderPort));
                    continue;
                }

                peers[playerId].active = true;
                peers[playerId].token = token;
                peers[playerId].address = sender;
                peers[playerId].port = senderPort;
                peers[playerId].lastSeen = now;

                sf::Packet welcome = tank_arena::protocol::makeWelcome(
                    static_cast<std::uint8_t>(playerId)
                );
                static_cast<void>(socket.send(welcome, *sender, senderPort));
            }
            else if (type == tank_arena::protocol::PlayerInput)
            {
                std::uint32_t token = 0;
                tank_arena::Input input;

                if (!tank_arena::protocol::readInputPayload(packet, token, input))
                {
                    continue;
                }

                const int playerId = findPeer(peers, token, sender, senderPort);
                if (playerId >= 0)
                {
                    inputs[playerId] = input;
                    peers[playerId].lastSeen = now;
                }
            }
        }

        world.players = 0;
        for (const Peer& peer : peers)
        {
            if (peer.active)
            {
                ++world.players;
            }
        }

        const float deltaTime = std::chrono::duration<float>(now - previousTick).count();
        previousTick = now;
        tank_arena::updateWorld(world, inputs, deltaTime);

        if (now - previousSnapshot >= std::chrono::milliseconds(33))
        {
            previousSnapshot = now;

            for (int index = 0; index < 2; ++index)
            {
                if (peers[index].active && peers[index].address)
                {
                    sf::Packet snapshot = tank_arena::protocol::makeSnapshot(
                        static_cast<std::uint8_t>(index),
                        world
                    );
                    static_cast<void>(socket.send(snapshot, *peers[index].address, peers[index].port));
                }
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}
