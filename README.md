# KUET Rickshaw Rush

**A mission-based rickshaw driving game set on a hand-mapped recreation of the Khulna University of Engineering & Technology (KUET) campus, written in C++17 with SFML 3 and a focus on object-oriented design.**

Every rickshaw, building, tree and lamp post is drawn from SFML shapes at run time. There are no sprite sheets.

<p align="center">
  <img alt="C++" src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white">
  <img alt="SFML" src="https://img.shields.io/badge/SFML-3.x-8CC445?style=for-the-badge&logo=sfml&logoColor=white">
  <img alt="Platform" src="https://img.shields.io/badge/Platform-Windows%20(MSYS2%2FUCRT64)-0078D6?style=for-the-badge&logo=windows&logoColor=white">
  <img alt="Build" src="https://img.shields.io/badge/Build-GCC%20%2B%20Make-4EAA25?style=for-the-badge&logo=gnu&logoColor=white">
  <img alt="License" src="https://img.shields.io/badge/License-Apache%202.0-blue.svg?style=for-the-badge">
</p>

![Login Screen](screenshots/01_login_screen.png)
![Dashboard](screenshots/02_driver_dashboard.png)

---

## Table of Contents

- [About](#about)
- [Screenshots](#screenshots)
- [Features](#features)
- [Tech Stack](#tech-stack)
- [The World Map](#the-world-map-2000-x-1500)
- [The Rickshaw](#the-rickshaw)
- [Passengers & Pickup](#passengers--pickup)
- [Mission System](#mission-system)
- [Account System & Security](#account-system--security)
- [Sound](#sound)
- [HUD & UI](#hud--ui)
- [Installation](#installation)
- [Usage](#usage)
- [Controls](#controls)
- [Testing](#testing)
- [Known Limitations](#known-limitations)
- [Project Structure](#project-structure)
- [Contributing](#contributing)
- [License](#license)
- [Acknowledgments](#acknowledgments)

---

## About

**KUET Rickshaw Rush** puts you behind the handlebars of a rickshaw on the KUET campus. Pick up passengers, beat the clock, meet each ride's conditions (no damage, no boost, enough fuel), spend your fares on garage upgrades, and design your own rides in a mini-map mission builder.

---

## Screenshots

| Screen | Preview |
|---|---|
| **Driver Portal (Login / Register)** | ![Login](screenshots/01_login_screen.png) |
| **Driver Dashboard** | ![Dashboard](screenshots/02_driver_dashboard.png) |
| **Garage / Upgrades** | ![Garage](screenshots/03_garage_upgrades.png) |
| **Mission 1: Campus Map** | ![Gameplay](screenshots/04_gameplay_map.png) |
| **On the road** | ![Driving](screenshots/05_gameplay_driving.png) |

> The menu screenshots were taken with an optional `background.png` photo in the game folder. That image is not part of this repository, so a fresh build shows the animated neon background on its own (see [Known Limitations](#known-limitations)).
>
> Press **F12** in-game to save your own screenshots as PNGs in the game folder.

---

## Features

- 2000 x 1500 campus map with 11 road segments and soft road-snapping
- 45 buildings in 8 colour-coded categories (academic, halls, female halls, gates, utility, service, mosque, monuments)
- Detailed procedural rickshaw: rotating pedal crank, spinning 4-spoke wheels, suspension bob, canopy, headlight beam
- 5 story missions with time limits and extra conditions, plus a custom mission builder with a mini-map picker
- Collisions with buildings and road hazards (potholes, speed breakers); gates, the library and monuments are drivable
- Garage upgrades saved per account: speed, fuel tank, armor, permanent turbo, 5 paint colours
- Synthesized engine, wind and UI sounds, plus streaming background music
- Minimap, and an off-screen compass arrow with live distance to the drop point
- Accounts with saved balance, unlocked missions, high score and upgrades; passwords stored as salted Argon2id hashes
- Pause, help, game-over and mission-complete overlays
- F12 screenshot capture
- Three time-of-day settings (`U` in game)

---

## Tech Stack

| Layer | Technology |
|---|---|
| Language | **C++17** |
| Graphics / Window / Audio | **SFML 3** (graphics, window, system, audio). Tested with 3.1.0, the version MSYS2 currently ships; the code also compiles against 3.0.2 |
| Password hashing | **libsodium** (`crypto_pwhash_str`, Argon2id) |
| Toolchain | **MSYS2 UCRT64**, GCC, GNU Make, pkg-config |
| Rendering | Procedural SFML shapes, no sprite sheets |
| Audio | Synthesized SFX and loops, streamed MP3 music |
| Persistence | Plain-text account file `users.txt` |
| Tests | [doctest](https://github.com/doctest/doctest) (vendored single header) |

> **SFML 3 API notes for contributors:**
> - `sf::Texture::create()` / `sf::Image::create()` don't exist; size constructors, `loadFromImage` and `texture.update(window)` are used for screenshots.
> - `setRotation` takes an `sf::Angle` (`sf::radians(...)` / `sf::degrees(...)`).
> - `sf::FloatRect` uses `.position` / `.size`.
> - `sf::Text` needs the `sf::Text(font, string, size)` constructor.

---

## The World Map (2000 x 1500)

### Coordinate & window system

- **World size:** 2000 x 1500 units
- **Window:** desktop resolution minus 100 px in each dimension (a 2560x1600 desktop opens a 2460x1500 window)
- **Camera:** follows the player

### Road network: 11 segments

| Seg | Type | Position (x, y) and size | Notes |
|---|---|---|---|
| 1 | Horizontal | `0, 1400`, W=2000 H=80 | Bottom main road |
| 2 | Horizontal | `400, 50`, W=1380 H=65 | Top road |
| 3 | Vertical | `1800, 50`, W=70 H=1400 | Right road |
| 4 | Vertical | `385, 0`, W=65 H=1500 | Left road |
| 5 | Horizontal | `620, 825`, W=700 H=60 | Central horizontal |
| 6 | Vertical | `1060, 340`, W=60 H=680 | Central vertical |
| 7 | Horizontal | `385, 560`, W=300 H=55 | Left horizontal |
| 8 | Horizontal | `450, 1240`, W=680 H=55 | Hall road |
| 9 | Vertical | `1380, 340`, W=60 H=900 | Right-mid vertical |
| 10 | Horizontal | `390, 380`, W=720 H=55 | Upper-mid horizontal |
| 11 | Horizontal | `1060, 285`, W=400 H=60 | North connector (Library / north campus) |

**Road snapping** (`nearestRoadCenter` / `applyRoadSnap` in `src/main.cpp`): while you drive, the game finds the closest road centre line within 60 px and pulls the rickshaw 10% of the way towards it each frame. You can still drive off-road; it just feels guided.

### 45 buildings

| Category | Colour |
|---|---|
| Academic | Blue |
| Hall | Orange |
| Gate | Brown |
| Utility | Gray |
| Service | Red |
| Female hall | Pink |
| Mosque | Teal |
| Monuments | White |

- **Left extension:** Sub-Station, Water Tower, Institute, 2 female halls, 2 male halls, Foreign Dormitory, TT&C, Staff Bungalow
- **North:** Staff Tower, KUET Library, KUET School, Guest/VIP House
- **ME & Rokeya:** ME Building, Rokeya Hall, VP Staff Residence, Textile Workshop, Garage/Workshop
- **Central:** Medical Center, CSE, CE, EEE, NAB-A/B/C/D, Central Computer Center, URP, Auditorium
- **Student welfare:** Sadar Mosque, New Academic Building, July Chattar, Shaheed Minar, SWC, ATM, Extension
- **Halls:** Lalon Shah, Amar Ekushey, Shaheed Smriti, Rashid
- **Gates:** Main, 2nd, Pocket (South), Pocket (North)

**Collision rule:** buildings whose name contains `Gate`, `Library`, `Minar`, `Chattar` or `Square` are passable, so you can drive through the gates, the library area and the monuments. Everything else blocks the rickshaw.

### Terrain & decor

- 3 grass zones, 5 ponds/lakes with a shimmer stripe, 2 gardens (Mango, Litchi), 3 play grounds
- 63 trees, 24 lamp posts, 6 benches, 6 flower beds, a zebra crossing
- 4 direction signs ("HALLS ->", "CSE ->", 2 x "LIBRARY ->")
- 9 road hazards: 5 potholes (15 damage) and 4 speed breakers (5 damage), at most one hit per second

---

## The Rickshaw

Implemented in `src/Rickshaw.cpp` / `include/Rickshaw.h`.

### Movement

- `W A S D` or arrow keys move in 8 directions (diagonals are normalised); the rickshaw turns smoothly to face its direction
- Base speed 200 units/s; driving burns 2 fuel/s
- `Left Shift` boosts speed x1.5 and burns an extra 1.5 fuel/s
- Turbo multiplies speed x2.5 while it is active
- The rickshaw stays inside the campus bounds
- At 0 fuel the rickshaw stops until you press `R` (mechanic: full fuel and hull)

### Upgrades (bought in the Garage, applied at the start of every mission)

| Upgrade | Levels | Cost (TK) | Effect in game |
|---|---|---|---|
| Speed Engine | 0-3 | 300 / 500 / 800 | Speed x `1.0 + 0.15 x level` (up to x1.45) |
| Fuel Tank | 0-3 | 200 / 350 / 600 | Tank holds `100 + 50 x level` (up to 250) |
| Armor Plating | 0-3 | 250 / 400 / 650 | Purchased and saved, but **does not yet reduce damage** (see [Known Limitations](#known-limitations)) |
| Permanent Turbo | 0/1 | 1000 | Turbo always on |
| Paint | 5 colours | 150 each | Classic Yellow, Crystal Blue, Racing Red, Royal Gold, Night Shadow |

Separately, pressing `T` during missions 4 and 5 or a custom ride turns turbo on until the next mission starts.

### Damage

`takeDamage` reduces hull health (never below 0) and notifies the active mission, which is how the "No Damage" condition is tracked. Running out of hull has no other effect.

---

## Passengers & Pickup

Implemented in `src/Passenger.cpp` / `include/Passenger.h`.

- Each story mission has one passenger at a fixed spot; a custom ride places one at your chosen pickup point
- Passengers are drawn with a light beacon and ground ring, and raise their arms and show a "!" when you are close
- Drive within **90 px** and press **Space** to pick them up; "PRESS SPACE TO PICK UP" appears when you are in range
- The mission timer starts at pickup

---

## Mission System

Implemented in `include/Missions.h` (base class `PassengerMission`, which implements `IMission`).

### Lifecycle

1. **Start:** resets the mission, shows "Find and pick up ..."
2. **Pickup:** starts the countdown
3. **Drive:** the HUD shows distance and time left; within **100 px** of the drop point the mission checks its conditions
4. **Conditions** (checked on arrival):
   - `TIME_ONLY`: arrive before the timer runs out (running out fails the mission at any time)
   - `NO_DAMAGE`: fails if any damage was taken since the mission started
   - `FUEL_LIMIT`: fails if remaining fuel is below the threshold (in fuel units)
   - `NO_BOOST`: fails if `Left Shift` was held at any point since the mission started
5. **Success:** the fare is added to your balance, the next mission is unlocked, and the mission-complete panel appears; press **Enter** for the next mission
6. **Failure:** game over panel; press **R** to retry the mission or **Esc** to quit

### The 5 story missions

| # | Rider | Route | Fare | Time | Extra conditions |
|---|---|---|---|---|---|
| 1 | Rahim (CSE Student) | Main Gate -> CSE Building | 50 TK | 60 s | none |
| 2 | Sultana (Library) | CSE -> KUET Library | 75 TK | 50 s | No Damage |
| 3 | Shahid (Student) | Library -> Shaheed Minar | 60 TK | 55 s | Fuel >= 50 |
| 4 | Liton (Hall Student) | Shaheed Minar -> Amar Ekushey Hall | 80 TK | 40 s | No Boost |
| 5 | Gate er Guard | Amar Ekushey Hall -> KUET Main Gate | 150 TK | 70 s | No Damage, Fuel >= 40, No Boost |

After mission 5, pressing Enter shows the final panel with "Missions Completed: 5 / 5"; press Esc to exit.

### Custom Mission Builder (`C` on the dashboard)

- A scaled mini-map shows buildings and roads, with a crosshair cursor
- **WASD / arrow keys** move the crosshair 15 units per press
- **Space** sets the pickup point (snapped to the nearest road), then the destination
- **`-` / `+`** change the fare (20-1000 TK, steps of 20); **`[` / `]`** change the time limit (10-300 s, steps of 5)
- **Enter** starts the ride; **Esc** or **C** returns to the dashboard
- Custom rides only have a time limit. They are practice rides: their fare is shown but **not added to your balance**, and they don't unlock missions. After delivering, press Enter to return to the dashboard.

---

## Account System & Security

Implemented in `src/Auth.cpp`, `src/PasswordHash.cpp` and `src/SafeFile.cpp`.

### Signing in

- Type a username and password (`Tab` switches fields) and press **Enter**
- If the username doesn't exist yet, a new account is created with that password
- New usernames must be **3-20 characters** from `A-Z a-z 0-9 _ . -` (no spaces)

### Save file (`users.txt`, created next to the game on first registration)

One account per line, separated by spaces:

```
username passwordHash earnings unlockedMission highScore speed fuel armor turbo paint
```

- **Passwords are never stored.** `passwordHash` is a libsodium `crypto_pwhash_str` string: Argon2id with a unique random salt for every password (libsodium's interactive profile: 2 passes, 64 MiB). Passwords are not printed or logged.
- **Older accounts keep working.** Earlier versions of the game stored passwords in a reversible encoding. Those accounts can still log in, and on their next successful login the password is converted to an Argon2id hash automatically.
- **The upgrade is one-way.** Once an account has been converted, builds of the game from before this change can't read converted accounts (they crash at login or when saving). Keep a copy of `users.txt` before upgrading if you might go back to an old build.
- **Saving is atomic.** The game writes `users.txt.tmp`, flushes it to disk, keeps the previous file as `users.txt.bak`, and then swaps the new file in. A crash or failed write can't leave `users.txt` empty, and if the file can't be read the game skips the save instead of overwriting it.
- Progress is saved when you complete a story mission and after every garage purchase.
- `users.txt`, `users.txt.tmp` and `users.txt.bak` contain private data and are git-ignored. Never commit them.

### Screen flow

| Screen | Purpose |
|---|---|
| `LoginScreen` | Username/password entry; signs in or registers |
| `DashboardScreen` | Balance, unlocked missions and high score; mission buttons `1-5`, `U`/`G` for the garage, `C` for the mission builder |
| `UpgradeScreen` | Garage: keys `1-4` buy upgrades, `5-9` buy paint, `Esc`/`Backspace` go back |
| `CustomMissionScreen` | The mission builder described above |
| `PlayingScreen` | Marks that a mission is running; the game world and HUD are drawn in `src/main.cpp` |

---

## Sound

Implemented in `src/SoundManager.cpp`.

- Engine rumble and wind noise are synthesized at start-up and loop while you drive; the engine pitch rises when boosting
- One-shot effects: click, success, error, pickup, damage, turbo, mission complete
- Background music streams from `assets/bg music.mp3` (the game runs silently if it is missing)
- Engine and wind stop when paused, on game over, on overlays and in menus

---

## HUD & UI

- **Top-left panel:** mission number, score, fuel bar, hull bar, timer bar (after pickup) and an objective box
- **Top-right:** minimap with your position
- **Drop point:** a pulsing gold diamond and "DROP POINT" label when on screen; otherwise a gold arrow at the screen edge with direction (N/S/E/W) and distance
- **Overlays:** pause menu (`P`/`Esc`), help (`H`), mission complete, game over
- Menus share a neon style (`UIPalette`, `drawNeonPanel`, `drawAnimatedNeonBackground` in `src/Auth.cpp`)
- **F12** saves `kuet_rickshaw_shot_NN.png` in the game folder

---

## Installation

The game is built on **Windows** with **MSYS2 UCRT64**. (The code is portable C++17, so it also builds on Linux or macOS with SFML 3 and libsodium installed.)

### 1. Install MSYS2 and the packages

Install [MSYS2](https://www.msys2.org/), open the **MSYS2 UCRT64** terminal, and run:

```bash
pacman -Syu
pacman -S --needed make \
    mingw-w64-ucrt-x86_64-gcc \
    mingw-w64-ucrt-x86_64-pkgconf \
    mingw-w64-ucrt-x86_64-sfml \
    mingw-w64-ucrt-x86_64-libsodium
```

The [CI workflow](.github/workflows/windows.yml) installs exactly these packages and prints the versions it built with.

### 2. Clone the repository

```bash
git clone https://github.com/RHMahi/KUET-Rickshaw-Rush.git
cd KUET-Rickshaw-Rush
```

### 3. Build and run

```bash
make          # builds game.exe
make run      # builds and starts the game
make test     # builds and runs the unit tests
make dist     # creates dist/ with game.exe, its DLLs and assets/
make clean    # removes build output
```

The Makefile finds SFML and libsodium through `pkg-config`, so it works wherever MSYS2 is installed.

### 4. Playing outside the MSYS2 terminal

`game.exe` needs the SFML, libsodium and GCC runtime DLLs. Run `make dist` and use the `dist/` folder: it contains `game.exe`, every DLL it needs from MSYS2, and `assets/`, so you can double-click the game or zip the folder and share it.

The game looks for `assets/` in the folder it is started from, so start it from the repository root (`make run`) or from inside `dist/`.

---

## Usage

1. **Launch** the game and sign in, or type a new username to register.
2. On the **Dashboard**, press `1`-`5` for an unlocked story mission, `U`/`G` for the **Garage**, or `C` for the **Custom Mission Builder**.
3. Drive to the passenger's beacon and press **Space** to pick them up.
4. Follow the gold diamond or the edge arrow to the drop point before time runs out, while meeting the mission's conditions.
5. Complete missions to earn TK and unlock the next one, then spend TK in the Garage.

### Example: building a custom ride

1. On the Dashboard, press **C**.
2. Move the crosshair with **WASD**/arrows and press **Space** to set the pickup point.
3. Move again and press **Space** to set the destination.
4. Adjust the fare with **`-`/`+`** and the time with **`[`/`]`**.
5. Press **Enter** to start.

---

## Controls

### Login

| Key | Action |
|---|---|
| Type | Enter username / password |
| `Tab` | Switch field |
| `Backspace` | Delete a character |
| `Enter` | Sign in, or register a new username |

### Dashboard

| Key | Action |
|---|---|
| `1` - `5` | Start an unlocked story mission |
| `U` / `G` | Open the Garage |
| `C` | Open the Custom Mission Builder |

There is no logout key; close the window to switch accounts.

### Garage

| Key | Action |
|---|---|
| `1` / `2` / `3` | Buy the next Speed / Fuel Tank / Armor level |
| `4` | Buy Permanent Turbo |
| `5` - `9` | Buy a paint colour |
| `Up` / `Down` | Move the highlight |
| `Esc` / `Backspace` | Back to the Dashboard |

### Custom Mission Builder

| Key | Action |
|---|---|
| `W A S D` / arrows | Move the crosshair |
| `Space` | Set pickup, then destination |
| `-` / `+` | Fare down / up |
| `[` / `]` | Time limit down / up |
| `Enter` | Start the ride |
| `Esc` / `C` | Back to the Dashboard |

### Driving

| Key | Action |
|---|---|
| `W A S D` / arrows | Drive |
| `Left Shift` | Boost (faster, more fuel; counts as "boost" for No Boost missions) |
| `Space` | Pick up the passenger |
| `T` | Turbo (missions 4-5 and custom rides) |
| `R` | Mechanic when out of fuel (full fuel and hull); retry on the game-over panel |
| `U` | Cycle time of day |
| `P` / `Esc` | Pause / resume |
| `H` | Show / hide help |
| `B` | Back to the Dashboard (while paused; resets the run) |
| `Q` | Quit (while paused) |
| `Enter` | Continue after a completed mission |
| `F12` | Save a screenshot |

---

## Testing

```bash
make test
```

Runs the unit tests in `tests/` (doctest). They need no window or GPU and cover:

- Password hashing, unique salts, legacy-account verification and migration
- Username rules, including the old "spaces in usernames" account-overwrite problem
- Atomic saving: backups, failed writes, unreadable or deleted `users.txt`
- Mission rules: timer, drop radius, No Damage / Fuel / No Boost, the mission table, custom rides
- Vehicle stats: fuel tank, damage, repair, turbo
- Map data: buildings, passable buildings, roads, reachable drop points

Tests use temporary files and never touch your `users.txt`. GitHub Actions runs the build, the tests and `make dist` on Windows for every push and pull request.

Gameplay, visuals and audio are checked by hand with the checklist in [docs/TESTING.md](docs/TESTING.md).

---

## Known Limitations

These are known differences between the game's intent and its current behaviour. They are left as they are for now so gameplay doesn't change unexpectedly:

- **Armor upgrades don't reduce damage yet.** The level is bought and saved, but damage is applied at full strength.
- **Fuel percentages assume a 100-unit tank.** With an upgraded tank the HUD can show over 100%, and the "Fuel > 50%" / "Fuel > 40%" conditions compare raw fuel units (50 / 40).
- **Holding Shift counts as boosting even when standing still** (and burns fuel), which fails No Boost missions.
- **The game world keeps running behind the menus.** Keys typed on the login screen or dashboard can move the hidden rickshaw; typing a space near the start can pick up mission 1's passenger early (use Pause, then `B`, to reset). Starting a mission from the dashboard doesn't move the rickshaw back to the start.
- **Passenger animations are static** (no bobbing or walking cycle yet).
- **Time of day is mostly hidden:** `U` changes a sky layer that sits under the campus, so it only shows past the map edge; the headlight beam is always on.
- **Mistyping a username creates a new empty account** instead of showing an error.
- **After mission 5** the panel says "Press ESC to exit", but Esc only works after pressing Enter.
- The dashboard can show "MISSIONS UNLOCKED 6 / 5" after the campaign; the high score is the total of the current session; the minimap direction marker always points the same way; F12 numbering restarts each launch and can overwrite earlier screenshots.
- Menus assume a large window: on small screens (for example 1366x768) the Custom Mission Builder's side panel is cut off.
- `background.png` (the menu photo in the screenshots) is optional and not included; `assets/lv1.tmx` is unused.

---

## Project Structure

```
KUET-Rickshaw-Rush/
├── src/
│   ├── main.cpp             # Game loop, world drawing, HUD, collisions, screenshots
│   ├── Auth.cpp             # Accounts, menu screens, Custom Mission Builder
│   ├── PasswordHash.cpp     # Argon2id hashing (libsodium) + legacy migration
│   ├── SafeFile.cpp         # Atomic file replace + safe reading
│   ├── Campus.cpp           # Campus map: buildings & road network
│   ├── Rickshaw.cpp         # Player vehicle: drawing, movement, stats
│   ├── Passenger.cpp        # Passengers and pickup
│   ├── Environment.cpp      # Sky / time-of-day layer
│   ├── Constants.cpp        # Global constants
│   └── SoundManager.cpp     # Synthesized SFX + music streaming
├── include/
│   ├── Auth.h               # Screens, user profile, account manager
│   ├── PasswordHash.h, SafeFile.h
│   ├── Campus.h             # Campus geometry
│   ├── Missions.h           # PassengerMission, Mission1-5, CustomMission
│   ├── MissionFlow.h        # Mission index guard
│   ├── Rickshaw.h, Passenger.h, Environment.h, Minimap.h
│   ├── GameObject.h / Vehicle.h / Interfaces.h   # Base classes
│   ├── CustomExceptions.h   # Fuel/time checks
│   ├── SoundManager.h
│   └── Constants.h
├── tests/                   # doctest unit tests (doctest.h is vendored, MIT)
├── docs/TESTING.md          # Manual gameplay test checklist
├── assets/
│   ├── fonts/               # LiberationSans-Regular.ttf + its licence (SIL OFL 1.1)
│   ├── bg music.mp3         # Background music
│   └── lv1.tmx              # Unused
├── screenshots/             # README images
├── .github/workflows/       # Windows CI
├── Makefile
├── LICENSE
└── README.md
```

Generated at run time (git-ignored): `users.txt`, `users.txt.bak`, `kuet_rickshaw_shot_NN.png`, `build/`, `dist/`.

---

## Contributing

Contributions are welcome: new missions, map extensions, bug fixes or performance work.

1. **Fork** the repository and create a branch: `git checkout -b feature/your-feature-name`
2. **Follow the existing style:** keep visuals procedural (SFML shapes), mind the SFML 3 API notes above, and match the naming in `Rickshaw`, `Passenger` and `Missions`.
3. **Test:** run `make test`, then play through at least one mission using [docs/TESTING.md](docs/TESTING.md).
4. **Never commit** `users.txt` or other personal data.
5. **Open a Pull Request** against `main` describing what changed and why, any new controls, files or dependencies, and screenshots (F12) for visual changes.

### Reporting bugs / suggesting features

Open an issue with your OS, MSYS2/SFML versions, steps to reproduce, and screenshots or console output where relevant.

---

## License

This project is licensed under the **Apache License 2.0**; see [LICENSE](LICENSE).

Third-party components:

- **Liberation Sans** font (`assets/fonts/`): SIL Open Font License 1.1, see `assets/fonts/LICENSE-LiberationSans.txt`
- **doctest** (`tests/doctest.h`): MIT License, see `tests/LICENSE-doctest.txt`
- **SFML** and **libsodium** are linked from MSYS2 packages: zlib/libpng license and ISC license respectively

---

## Acknowledgments

- Built for and inspired by the **Khulna University of Engineering & Technology (KUET)** campus
- Powered by [SFML](https://www.sfml-dev.org/) and [libsodium](https://doc.libsodium.org/)
- Thanks to everyone who play-tested missions and reported bugs

---

<p align="center">Made with a lot of repair rides and cups of cha by the KUET Rickshaw Rush team.</p>
