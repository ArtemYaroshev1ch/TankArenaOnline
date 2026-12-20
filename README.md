# Steel Front: Tank Arena

A university coursework project: a two-player online tank duel built with C++17, SFML 3.1, and CMake.

## Build in Visual Studio

1. Open this folder with **File → Open → Folder...**.
2. Let CMake configure the project. On the first configure, CMake downloads SFML, so Git and an internet connection are needed.
3. Build all targets. The startup target is `tank_client`.
4. Run `tank_server` first, then launch two copies of `tank_client`.

Visual Studio places executables under its generated `out/build` directory. The exact subfolder depends on the selected CMake configuration.

## Local match

The default server address is `127.0.0.1` and the default UDP port is `53000`. Start the server and both clients on the same computer to play locally.

Set these environment variables before launching the programs:

- `TANK_SERVER_PORT` sets the server port. The default is `53000`.
- `TANK_SERVER_HOST` sets the IPv4 address the clients connect to. The default is `127.0.0.1`.

## Match across networks

Run `tank_server` on a computer that can receive internet traffic. Allow UDP traffic to the selected port in its firewall and router. Set `TANK_SERVER_HOST` on both clients to that server's public IPv4 address. A public server or router port forwarding is required when the server is behind a home router.

## Controls

- `W` / `S`: drive forward or backward
- `A` / `D`: rotate the hull
- Mouse: aim the turret
- Hold left mouse button: fire
- `R`: restart after a round ends

The hull and turret rotate independently. The server simulates movement, obstacles, shells, damage, and match results. Clients render the arena, impacts, muzzle flashes, and explosions.

## Project layout

- `src/client`: game window, rendering, controls, and network client
- `src/server`: UDP match server
- `src/game_logic`: shared game rules, built as a dynamic library
- `tests`: small unit tests for the shared game rules
- `include/tank_arena`: shared game and packet types

The client uses a system font when one is available. If no supported system font is found, the game still runs with the shape-based HUD.
