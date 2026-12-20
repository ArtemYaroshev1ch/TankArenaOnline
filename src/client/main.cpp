#include "tank_arena/game.hpp"
#include "tank_arena/protocol.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <random>
#include <string>
#include <SFML/Graphics.hpp>

namespace
{
constexpr float Pi = 3.14159265358979323846f;

sf::Vector2f point(tank_arena::Vec2 value)
{
    return {value.x, value.y};
}

tank_arena::Vec2 rotateLocal(tank_arena::Vec2 value, float angle)
{
    const float radians = angle * Pi / 180.f;
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);
    return {
        value.x * cosine - value.y * sine,
        value.x * sine + value.y * cosine
    };
}

tank_arena::Vec2 directionFromAngle(float angle)
{
    const float radians = angle * Pi / 180.f;
    return {std::sin(radians), -std::cos(radians)};
}

bool loadFont(sf::Font& font)
{
#ifdef _WIN32
    const std::array<std::string, 3> paths = {
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/verdana.ttf"
    };
#elif __APPLE__
    const std::array<std::string, 3> paths = {
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/SFNS.ttf",
        "/Library/Fonts/Arial.ttf"
    };
#else
    const std::array<std::string, 3> paths = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf"
    };
#endif

    for (const std::string& path : paths)
    {
        if (font.openFromFile(path))
        {
            return true;
        }
    }

    return false;
}

void drawText(
    sf::RenderWindow& window,
    const sf::Font& font,
    const std::string& value,
    unsigned int size,
    sf::Vector2f position,
    sf::Color color
)
{
    sf::Text text(font, value, size);
    text.setPosition(position);
    text.setFillColor(color);
    window.draw(text);
}

void drawArena(sf::RenderWindow& window)
{
    window.clear(sf::Color(13, 18, 27));

    sf::RectangleShape frame(sf::Vector2f(936.f, 622.f));
    frame.setPosition(sf::Vector2f(32.f, 40.f));
    frame.setFillColor(sf::Color(26, 34, 43));
    frame.setOutlineThickness(3.f);
    frame.setOutlineColor(sf::Color(86, 103, 113));
    window.draw(frame);

    sf::RectangleShape field(sf::Vector2f(900.f, 590.f));
    field.setPosition(sf::Vector2f(50.f, 56.f));
    field.setFillColor(sf::Color(37, 54, 53));
    window.draw(field);

    for (int row = 0; row < 12; ++row)
    {
        for (int column = 0; column < 18; ++column)
        {
            if ((row + column) % 3 == 0)
            {
                sf::RectangleShape patch(sf::Vector2f(47.f, 47.f));
                patch.setPosition(sf::Vector2f(
                    54.f + column * 50.f,
                    60.f + row * 49.f
                ));
                patch.setFillColor(sf::Color(52, 69, 63, 70));
                window.draw(patch);
            }
        }
    }

    for (int index = 0; index < 56; ++index)
    {
        const float x = 68.f + static_cast<float>((index * 149) % 862);
        const float y = 72.f + static_cast<float>((index * 83) % 554);
        sf::CircleShape fleck(1.5f + static_cast<float>(index % 3));
        fleck.setPosition(sf::Vector2f(x, y));
        fleck.setFillColor(index % 2 == 0
            ? sf::Color(112, 132, 105, 75)
            : sf::Color(22, 34, 34, 90));
        window.draw(fleck);
    }

    sf::RectangleShape upperTrim(sf::Vector2f(900.f, 3.f));
    upperTrim.setPosition(sf::Vector2f(50.f, 56.f));
    upperTrim.setFillColor(sf::Color(118, 142, 135));
    window.draw(upperTrim);

    sf::RectangleShape lowerTrim(sf::Vector2f(900.f, 3.f));
    lowerTrim.setPosition(sf::Vector2f(50.f, 643.f));
    lowerTrim.setFillColor(sf::Color(20, 29, 34));
    window.draw(lowerTrim);

    for (int index = 0; index < 12; ++index)
    {
        sf::CircleShape bolt(3.f);
        bolt.setPosition(sf::Vector2f(43.f, 72.f + index * 50.f));
        bolt.setFillColor(sf::Color(121, 136, 141));
        window.draw(bolt);
        bolt.setPosition(sf::Vector2f(948.f, 72.f + index * 50.f));
        window.draw(bolt);
    }
}

void drawObstacle(sf::RenderWindow& window, const tank_arena::Obstacle& obstacle)
{
    const sf::Vector2f position = point(obstacle.position);
    const sf::Vector2f size = point(obstacle.size);

    if (obstacle.kind == tank_arena::ObstacleKind::Crate)
    {
        sf::RectangleShape shadow(size);
        shadow.setPosition(position + sf::Vector2f(5.f, 7.f));
        shadow.setFillColor(sf::Color(8, 12, 14, 100));
        window.draw(shadow);

        sf::RectangleShape box(size);
        box.setPosition(position);
        box.setFillColor(sf::Color(137, 82, 47));
        box.setOutlineThickness(3.f);
        box.setOutlineColor(sf::Color(61, 43, 34));
        window.draw(box);

        const float diagonal = std::sqrt(size.x * size.x + size.y * size.y);
        const float angle = std::atan2(size.y, size.x) * 180.f / Pi;
        const sf::Vector2f center = position + size / 2.f;

        sf::RectangleShape brace(sf::Vector2f(diagonal, 8.f));
        brace.setOrigin(sf::Vector2f(diagonal / 2.f, 4.f));
        brace.setPosition(center);
        brace.setFillColor(sf::Color(84, 49, 31));
        brace.setRotation(sf::degrees(angle));
        window.draw(brace);
        brace.setRotation(sf::degrees(-angle));
        window.draw(brace);

        sf::RectangleShape band(sf::Vector2f(size.x, 6.f));
        band.setPosition(sf::Vector2f(position.x, position.y + size.y / 2.f - 3.f));
        band.setFillColor(sf::Color(179, 132, 73));
        window.draw(band);
        return;
    }

    if (obstacle.kind == tank_arena::ObstacleKind::Sandbags)
    {
        const float stepX = (size.x - 34.f) / 3.f;

        for (int row = 0; row < 3; ++row)
        {
            for (int column = 0; column < 4; ++column)
            {
                sf::CircleShape bag(11.f);
                bag.setScale(sf::Vector2f(1.55f, 0.82f));
                bag.setPosition(sf::Vector2f(
                    position.x + column * stepX,
                    position.y + row * 14.f
                ));
                bag.setFillColor((row + column) % 2 == 0
                    ? sf::Color(155, 133, 91)
                    : sf::Color(128, 112, 79));
                bag.setOutlineThickness(1.5f);
                bag.setOutlineColor(sf::Color(72, 65, 50));
                window.draw(bag);
            }
        }
        return;
    }

    if (obstacle.kind == tank_arena::ObstacleKind::Bush)
    {
        sf::RectangleShape shadow(size);
        shadow.setPosition(position + sf::Vector2f(5.f, 7.f));
        shadow.setFillColor(sf::Color(8, 16, 12, 75));
        window.draw(shadow);

        const std::array<sf::Vector2f, 7> leaves = {
            sf::Vector2f(20.f, 31.f), sf::Vector2f(42.f, 19.f),
            sf::Vector2f(65.f, 24.f), sf::Vector2f(83.f, 38.f),
            sf::Vector2f(58.f, 51.f), sf::Vector2f(32.f, 50.f),
            sf::Vector2f(72.f, 47.f)
        };
        const std::array<sf::Color, 7> colors = {
            sf::Color(42, 98, 57), sf::Color(65, 133, 71),
            sf::Color(49, 116, 63), sf::Color(38, 89, 54),
            sf::Color(73, 139, 75), sf::Color(53, 119, 65),
            sf::Color(47, 105, 57)
        };

        for (std::size_t index = 0; index < leaves.size(); ++index)
        {
            const float radius = index % 2 == 0 ? 21.f : 19.f;
            sf::CircleShape leaf(radius);
            leaf.setOrigin(sf::Vector2f(radius, radius));
            leaf.setPosition(position + leaves[index]);
            leaf.setFillColor(colors[index]);
            leaf.setOutlineThickness(2.f);
            leaf.setOutlineColor(sf::Color(27, 62, 39));
            window.draw(leaf);
        }
        return;
    }

    auto drawStone = [&](float x, float y, float width, float height, sf::Color color)
    {
        sf::RectangleShape stone(sf::Vector2f(width, height));
        stone.setPosition(position + sf::Vector2f(x, y));
        stone.setFillColor(color);
        stone.setOutlineThickness(2.f);
        stone.setOutlineColor(sf::Color(51, 56, 57));
        window.draw(stone);
    };

    sf::RectangleShape ruinShadow(size);
    ruinShadow.setPosition(position + sf::Vector2f(5.f, 7.f));
    ruinShadow.setFillColor(sf::Color(8, 11, 13, 95));
    window.draw(ruinShadow);
    drawStone(0.f, 39.f, 43.f, 25.f, sf::Color(101, 105, 103));
    drawStone(24.f, 23.f, 48.f, 41.f, sf::Color(132, 133, 127));
    drawStone(62.f, 36.f, 55.f, 28.f, sf::Color(91, 96, 95));
    drawStone(11.f, 12.f, 31.f, 27.f, sf::Color(120, 122, 116));
    drawStone(52.f, 0.f, 31.f, 27.f, sf::Color(105, 108, 105));
    drawStone(91.f, 13.f, 29.f, 29.f, sf::Color(137, 136, 126));
}

void drawTank(
    sf::RenderWindow& window,
    const tank_arena::Tank& tank,
    sf::Color bodyColor,
    sf::Color accentColor
)
{
    const sf::Vector2f position = point(tank.position);
    const sf::Color darkColor(25, 30, 36);
    const sf::Color trackColor(39, 44, 49);

    sf::CircleShape shadow(32.f);
    shadow.setOrigin(sf::Vector2f(32.f, 32.f));
    shadow.setScale(sf::Vector2f(1.35f, 0.72f));
    shadow.setPosition(position + sf::Vector2f(5.f, 9.f));
    shadow.setFillColor(sf::Color(4, 8, 10, 115));
    window.draw(shadow);

    for (int side : {-1, 1})
    {
        const tank_arena::Vec2 trackOffset = rotateLocal(
            {27.f * static_cast<float>(side), 0.f},
            tank.bodyAngle
        );

        sf::RectangleShape track(sf::Vector2f(20.f, 76.f));
        track.setOrigin(sf::Vector2f(10.f, 38.f));
        track.setPosition(position + point(trackOffset));
        track.setRotation(sf::degrees(tank.bodyAngle));
        track.setFillColor(trackColor);
        track.setOutlineThickness(2.f);
        track.setOutlineColor(sf::Color(13, 17, 22));
        window.draw(track);

        for (int wheelIndex = 0; wheelIndex < 5; ++wheelIndex)
        {
            const tank_arena::Vec2 wheelOffset = rotateLocal(
                {27.f * static_cast<float>(side), -28.f + wheelIndex * 14.f},
                tank.bodyAngle
            );

            sf::CircleShape wheel(6.f);
            wheel.setOrigin(sf::Vector2f(6.f, 6.f));
            wheel.setPosition(position + point(wheelOffset));
            wheel.setFillColor(sf::Color(112, 119, 120));
            wheel.setOutlineThickness(1.5f);
            wheel.setOutlineColor(sf::Color(20, 24, 28));
            window.draw(wheel);
        }
    }

    sf::ConvexShape hull(8);
    hull.setPoint(0, sf::Vector2f(-16.f, -34.f));
    hull.setPoint(1, sf::Vector2f(16.f, -34.f));
    hull.setPoint(2, sf::Vector2f(24.f, -22.f));
    hull.setPoint(3, sf::Vector2f(24.f, 22.f));
    hull.setPoint(4, sf::Vector2f(16.f, 34.f));
    hull.setPoint(5, sf::Vector2f(-16.f, 34.f));
    hull.setPoint(6, sf::Vector2f(-24.f, 22.f));
    hull.setPoint(7, sf::Vector2f(-24.f, -22.f));
    hull.setPosition(position);
    hull.setRotation(sf::degrees(tank.bodyAngle));
    hull.setFillColor(bodyColor);
    hull.setOutlineThickness(3.f);
    hull.setOutlineColor(darkColor);
    window.draw(hull);

    const tank_arena::Vec2 frontOffset = rotateLocal({0.f, -21.f}, tank.bodyAngle);
    sf::RectangleShape frontPlate(sf::Vector2f(30.f, 12.f));
    frontPlate.setOrigin(sf::Vector2f(15.f, 6.f));
    frontPlate.setPosition(position + point(frontOffset));
    frontPlate.setRotation(sf::degrees(tank.bodyAngle));
    frontPlate.setFillColor(accentColor);
    frontPlate.setOutlineThickness(1.5f);
    frontPlate.setOutlineColor(darkColor);
    window.draw(frontPlate);

    const tank_arena::Vec2 stripeOffset = rotateLocal({0.f, 18.f}, tank.bodyAngle);
    sf::RectangleShape rearPlate(sf::Vector2f(25.f, 5.f));
    rearPlate.setOrigin(sf::Vector2f(12.5f, 2.5f));
    rearPlate.setPosition(position + point(stripeOffset));
    rearPlate.setRotation(sf::degrees(tank.bodyAngle));
    rearPlate.setFillColor(sf::Color(28, 35, 40));
    window.draw(rearPlate);

    sf::RectangleShape barrel(sf::Vector2f(13.f, 84.f));
    barrel.setOrigin(sf::Vector2f(6.5f, 77.f));
    barrel.setPosition(position);
    barrel.setRotation(sf::degrees(tank.turretAngle));
    barrel.setFillColor(darkColor);
    barrel.setOutlineThickness(1.5f);
    barrel.setOutlineColor(sf::Color(12, 16, 20));
    window.draw(barrel);

    const tank_arena::Vec2 barrelDirection = directionFromAngle(tank.turretAngle);
    const sf::Vector2f muzzlePosition(
        position.x + barrelDirection.x * 77.f,
        position.y + barrelDirection.y * 77.f
    );

    sf::RectangleShape muzzle(sf::Vector2f(21.f, 13.f));
    muzzle.setOrigin(sf::Vector2f(10.5f, 6.5f));
    muzzle.setPosition(muzzlePosition);
    muzzle.setRotation(sf::degrees(tank.turretAngle));
    muzzle.setFillColor(sf::Color(108, 119, 122));
    muzzle.setOutlineThickness(1.5f);
    muzzle.setOutlineColor(darkColor);
    window.draw(muzzle);

    sf::CircleShape turretBase(19.f);
    turretBase.setOrigin(sf::Vector2f(19.f, 19.f));
    turretBase.setPosition(position);
    turretBase.setFillColor(darkColor);
    window.draw(turretBase);

    sf::CircleShape turret(16.f, 8);
    turret.setOrigin(sf::Vector2f(16.f, 16.f));
    turret.setPosition(position);
    turret.setRotation(sf::degrees(tank.turretAngle));
    turret.setFillColor(bodyColor);
    turret.setOutlineThickness(2.f);
    turret.setOutlineColor(darkColor);
    window.draw(turret);

    sf::CircleShape hatch(5.f);
    hatch.setOrigin(sf::Vector2f(5.f, 5.f));
    hatch.setPosition(position);
    hatch.setFillColor(accentColor);
    hatch.setOutlineThickness(1.f);
    hatch.setOutlineColor(darkColor);
    window.draw(hatch);
}

void drawWreck(sf::RenderWindow& window, tank_arena::Vec2 position)
{
    sf::CircleShape burn(28.f);
    burn.setOrigin(sf::Vector2f(28.f, 28.f));
    burn.setScale(sf::Vector2f(1.2f, 0.72f));
    burn.setPosition(point(position));
    burn.setFillColor(sf::Color(43, 33, 30));
    burn.setOutlineThickness(3.f);
    burn.setOutlineColor(sf::Color(108, 59, 34));
    window.draw(burn);

    sf::RectangleShape scrap(sf::Vector2f(42.f, 12.f));
    scrap.setOrigin(sf::Vector2f(21.f, 6.f));
    scrap.setPosition(point(position));
    scrap.setRotation(sf::degrees(34.f));
    scrap.setFillColor(sf::Color(65, 70, 67));
    window.draw(scrap);
}

void drawBullet(sf::RenderWindow& window, const tank_arena::Bullet& bullet)
{
    const float angle = std::atan2(bullet.velocity.y, bullet.velocity.x) * 180.f / Pi;
    const sf::Color color = bullet.owner == 0
        ? sf::Color(118, 224, 255)
        : sf::Color(255, 142, 105);

    sf::RectangleShape trail(sf::Vector2f(28.f, 4.f));
    trail.setOrigin(sf::Vector2f(28.f, 2.f));
    trail.setPosition(point(bullet.position));
    trail.setRotation(sf::degrees(angle));
    trail.setFillColor(sf::Color(color.r, color.g, color.b, 125));
    window.draw(trail);

    sf::CircleShape core(4.f);
    core.setOrigin(sf::Vector2f(4.f, 4.f));
    core.setPosition(point(bullet.position));
    core.setFillColor(sf::Color(255, 238, 185));
    window.draw(core);
}

void drawExplosion(sf::RenderWindow& window, const tank_arena::Explosion& explosion)
{
    const float progress = std::clamp(explosion.age / 0.62f, 0.f, 1.f);
    const sf::Vector2f center = point(explosion.position);
    const std::uint8_t alpha = static_cast<std::uint8_t>(255.f * (1.f - progress));
    const float radius = (explosion.directHit ? 18.f : 10.f) + progress * 42.f;

    sf::CircleShape ring(radius);
    ring.setOrigin(sf::Vector2f(radius, radius));
    ring.setPosition(center);
    ring.setFillColor(sf::Color(0, 0, 0, 0));
    ring.setOutlineThickness(explosion.directHit ? 4.f : 2.5f);
    ring.setOutlineColor(sf::Color(255, 133, 55, alpha));
    window.draw(ring);

    sf::CircleShape smoke(radius * 0.48f);
    smoke.setOrigin(sf::Vector2f(radius * 0.48f, radius * 0.48f));
    smoke.setPosition(center + sf::Vector2f(0.f, progress * 12.f));
    smoke.setFillColor(sf::Color(53, 49, 46, static_cast<std::uint8_t>(alpha * 0.55f)));
    window.draw(smoke);

    for (int index = 0; index < 12; ++index)
    {
        const float angle = index * (2.f * Pi / 12.f) + explosion.age * 2.2f;
        const float distance = 9.f + progress * (explosion.directHit ? 66.f : 43.f);
        const float particleSize = 4.5f * (1.f - progress) + 1.f;
        const sf::Vector2f offset(std::cos(angle) * distance, std::sin(angle) * distance);

        sf::CircleShape spark(particleSize);
        spark.setOrigin(sf::Vector2f(particleSize, particleSize));
        spark.setPosition(center + offset);
        spark.setFillColor(index % 3 == 0
            ? sf::Color(255, 226, 130, alpha)
            : sf::Color(255, 112, 46, alpha));
        window.draw(spark);
    }
}

void drawHealthPanel(
    sf::RenderWindow& window,
    const sf::Font* font,
    const std::string& label,
    int playerId,
    int health,
    int score,
    sf::Color color,
    float x
)
{
    sf::RectangleShape panel(sf::Vector2f(250.f, 38.f));
    panel.setPosition(sf::Vector2f(x, 8.f));
    panel.setFillColor(sf::Color(20, 27, 35, 230));
    panel.setOutlineThickness(1.5f);
    panel.setOutlineColor(sf::Color(76, 91, 99));
    window.draw(panel);

    if (font != nullptr)
    {
        drawText(window, *font, label, 12, sf::Vector2f(x + 10.f, 9.f), sf::Color(197, 211, 210));
        drawText(window, *font, playerId == 0 ? "P1" : "P2", 12, sf::Vector2f(x + 205.f, 9.f), color);
    }

    for (int index = 0; index < 5; ++index)
    {
        sf::RectangleShape segment(sf::Vector2f(28.f, 8.f));
        segment.setPosition(sf::Vector2f(x + 10.f + index * 32.f, 29.f));
        segment.setFillColor(index < health ? color : sf::Color(54, 62, 68));
        window.draw(segment);
    }

    for (int index = 0; index < 3; ++index)
    {
        sf::CircleShape marker(3.5f);
        marker.setPosition(sf::Vector2f(x + 190.f + index * 13.f, 30.f));
        marker.setFillColor(index < score ? sf::Color(255, 207, 97) : sf::Color(70, 78, 82));
        window.draw(marker);
    }
}

void drawCrosshair(sf::RenderWindow& window, sf::Vector2f position)
{
    sf::CircleShape ring(9.f);
    ring.setOrigin(sf::Vector2f(9.f, 9.f));
    ring.setPosition(position);
    ring.setFillColor(sf::Color(0, 0, 0, 0));
    ring.setOutlineThickness(1.5f);
    ring.setOutlineColor(sf::Color(227, 241, 220, 220));
    window.draw(ring);

    const std::array<sf::Vector2f, 4> offsets = {
        sf::Vector2f(-17.f, 0.f), sf::Vector2f(13.f, 0.f),
        sf::Vector2f(0.f, -17.f), sf::Vector2f(0.f, 13.f)
    };

    for (const sf::Vector2f& offset : offsets)
    {
        sf::RectangleShape tick(sf::Vector2f(5.f, 2.f));
        tick.setPosition(position + offset);
        tick.setFillColor(sf::Color(227, 241, 220, 220));
        if (offset.y != 0.f)
        {
            tick.setRotation(sf::degrees(90.f));
        }
        window.draw(tick);
    }
}

std::string environmentValue(const char* name, const char* fallback)
{
    const char* value = std::getenv(name);
    return value == nullptr || *value == '\0' ? fallback : value;
}

unsigned short environmentPort()
{
    const std::string value = environmentValue("TANK_SERVER_PORT", "53000");
    const long parsed = std::strtol(value.c_str(), nullptr, 10);
    return parsed < 1 || parsed > 65535 ? 53000 : static_cast<unsigned short>(parsed);
}
}

int main()
{
    const std::string host = environmentValue("TANK_SERVER_HOST", "127.0.0.1");
    const auto serverAddress = sf::IpAddress::resolve(host);
    if (!serverAddress)
    {
        std::cerr << "TANK_SERVER_HOST must contain an IPv4 address\n";
        return 1;
    }

    sf::UdpSocket socket;
    if (socket.bind(sf::Socket::AnyPort) != sf::Socket::Status::Done)
    {
        std::cerr << "Could not open a local UDP port\n";
        return 1;
    }
    socket.setBlocking(false);

    std::random_device randomDevice;
    std::mt19937 randomGenerator(randomDevice());
    std::uint32_t token = randomGenerator();
    if (token == 0)
    {
        token = 1;
    }

    sf::RenderWindow window(
        sf::VideoMode({1000u, 700u}),
        "STEEL FRONT | TANK ARENA"
    );
    window.setFramerateLimit(60);

    sf::Font font;
    const bool hasFont = loadFont(font);
    const sf::Font* fontPointer = hasFont ? &font : nullptr;

    tank_arena::World world = tank_arena::createWorld();
    int playerId = -1;
    bool serverFull = false;
    sf::Clock joinClock;
    sf::Clock inputClock;
    sf::Clock serverClock;

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
        }

        if (joinClock.getElapsedTime().asSeconds() >= 0.55f)
        {
            sf::Packet join = tank_arena::protocol::makeJoin(token);
            static_cast<void>(socket.send(join, *serverAddress, environmentPort()));
            joinClock.restart();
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
            if (!(packet >> type))
            {
                continue;
            }

            if (type == tank_arena::protocol::Welcome)
            {
                std::uint8_t assignedPlayer = 0;
                if (packet >> assignedPlayer)
                {
                    playerId = assignedPlayer;
                    serverFull = false;
                    serverClock.restart();
                }
            }
            else if (type == tank_arena::protocol::Full)
            {
                serverFull = true;
            }
            else if (type == tank_arena::protocol::Snapshot)
            {
                std::uint8_t snapshotPlayer = 0;
                if (tank_arena::protocol::readSnapshotPayload(packet, snapshotPlayer, world))
                {
                    playerId = snapshotPlayer;
                    serverFull = false;
                    serverClock.restart();
                }
            }
        }

        if (playerId >= 0 && inputClock.getElapsedTime().asSeconds() >= 0.033f)
        {
            tank_arena::Input input;

            const bool forward = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W);
            const bool reverse = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S);
            const bool left = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A);
            const bool right = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D);

            input.throttle = forward == reverse ? 0.f : (forward ? 1.f : -1.f);
            input.turn = left == right ? 0.f : (right ? 1.f : -1.f);
            input.fire = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
            input.restart = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R);

            const sf::Vector2f mousePosition =
                window.mapPixelToCoords(sf::Mouse::getPosition(window));
            const tank_arena::Tank& localTank = world.tanks[playerId];
            const float dx = mousePosition.x - localTank.position.x;
            const float dy = mousePosition.y - localTank.position.y;
            input.aimAngle = std::atan2(dy, dx) * 180.f / Pi + 90.f;

            sf::Packet inputPacket = tank_arena::protocol::makeInput(token, input);
            static_cast<void>(socket.send(inputPacket, *serverAddress, environmentPort()));
            inputClock.restart();
        }

        drawArena(window);

        for (const tank_arena::Obstacle& obstacle : tank_arena::obstacles())
        {
            drawObstacle(window, obstacle);
        }

        for (const tank_arena::Explosion& explosion : world.explosions)
        {
            drawExplosion(window, explosion);
        }

        for (const tank_arena::Bullet& bullet : world.bullets)
        {
            drawBullet(window, bullet);
        }

        const sf::Color blue(64, 174, 218);
        const sf::Color blueAccent(153, 226, 239);
        const sf::Color red(208, 76, 65);
        const sf::Color redAccent(255, 176, 126);

        if (world.tanks[0].active)
        {
            drawTank(window, world.tanks[0], blue, blueAccent);
        }
        else
        {
            drawWreck(window, world.tanks[0].position);
        }

        if (world.tanks[1].active)
        {
            drawTank(window, world.tanks[1], red, redAccent);
        }
        else
        {
            drawWreck(window, world.tanks[1].position);
        }

        drawHealthPanel(
            window, fontPointer, "FIELD UNIT", 0,
            world.tanks[0].health, world.scores[0], blue, 54.f
        );
        drawHealthPanel(
            window, fontPointer, "RIVAL UNIT", 1,
            world.tanks[1].health, world.scores[1], red, 696.f
        );

        if (fontPointer != nullptr)
        {
            drawText(
                window, *fontPointer, "STEEL FRONT", 16,
                sf::Vector2f(427.f, 8.f), sf::Color(223, 231, 220)
            );
            drawText(
                window, *fontPointer, "ONLINE DUEL", 9,
                sf::Vector2f(452.f, 27.f), sf::Color(130, 157, 157)
            );
            drawText(
                window, *fontPointer, "W / S DRIVE     A / D TURN     MOUSE AIM     LMB FIRE",
                11, sf::Vector2f(318.f, 670.f), sf::Color(175, 192, 189)
            );
        }

        if (world.players < 2 || playerId < 0 || serverClock.getElapsedTime().asSeconds() > 2.5f)
        {
            sf::RectangleShape waitingPanel(sf::Vector2f(330.f, 70.f));
            waitingPanel.setOrigin(sf::Vector2f(165.f, 35.f));
            waitingPanel.setPosition(sf::Vector2f(500.f, 350.f));
            waitingPanel.setFillColor(sf::Color(13, 20, 28, 225));
            waitingPanel.setOutlineThickness(2.f);
            waitingPanel.setOutlineColor(sf::Color(110, 142, 145));
            window.draw(waitingPanel);

            const std::string message = serverFull
                ? "SERVER FULL"
                : (playerId < 0 ? "CONNECTING TO SERVER" : "WAITING FOR RIVAL");

            if (fontPointer != nullptr)
            {
                drawText(
                    window, *fontPointer, message, 17,
                    sf::Vector2f(500.f - message.size() * 4.6f, 329.f),
                    sf::Color(225, 233, 221)
                );
                drawText(
                    window, *fontPointer, "THE ARENA WILL BEGIN WHEN BOTH UNITS ARE READY",
                    9, sf::Vector2f(363.f, 358.f), sf::Color(143, 166, 162)
                );
            }

            for (int index = 0; index < 3; ++index)
            {
                sf::CircleShape indicator(3.5f);
                indicator.setOrigin(sf::Vector2f(3.5f, 3.5f));
                indicator.setPosition(sf::Vector2f(482.f + index * 18.f, 385.f));
                indicator.setFillColor(sf::Color(121, 209, 195));
                window.draw(indicator);
            }
        }

        if (world.gameOver)
        {
            sf::RectangleShape resultPanel(sf::Vector2f(360.f, 112.f));
            resultPanel.setOrigin(sf::Vector2f(180.f, 56.f));
            resultPanel.setPosition(sf::Vector2f(500.f, 350.f));
            resultPanel.setFillColor(sf::Color(13, 20, 28, 235));
            resultPanel.setOutlineThickness(2.f);
            resultPanel.setOutlineColor(sf::Color(236, 167, 83));
            window.draw(resultPanel);

            if (fontPointer != nullptr)
            {
                const std::string result = world.winner == playerId ? "VICTORY" : "DEFEAT";
                drawText(
                    window, *fontPointer, result, 25,
                    sf::Vector2f(500.f - result.size() * 7.f, 315.f),
                    world.winner == playerId ? sf::Color(144, 226, 174) : sf::Color(239, 133, 112)
                );
                drawText(
                    window, *fontPointer, "PRESS R TO REDEPLOY",
                    12, sf::Vector2f(424.f, 363.f), sf::Color(207, 213, 203)
                );
            }
        }

        drawCrosshair(
            window,
            window.mapPixelToCoords(sf::Mouse::getPosition(window))
        );

        window.display();
    }
}
