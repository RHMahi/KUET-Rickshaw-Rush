# KUET Rickshaw Rush

<h2 align="center">🛺 <a href="https://kuet-rickshaw-rush.vercel.app">Play it now in your browser</a></h2>

<p align="center"><b><a href="https://kuet-rickshaw-rush.vercel.app">kuet-rickshaw-rush.vercel.app</a></b><br>Free, nothing to install. On a phone, turn on the on-screen controller.</p>

**A mission-based rickshaw driving game set on a hand-mapped recreation of the Khulna University of Engineering & Technology (KUET) campus, written in C++17 with SFML 3 and a focus on object-oriented design.**

Every rickshaw, building, tree and lamp post is drawn from SFML shapes at run time, and so are the menus, which look like Bangladeshi rickshaw art: painted plates, lotus, peacocks and hand lettering. There are no sprite sheets.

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
| **Log in / Register** | ![Login](screenshots/01_login_screen.png) |
| **Dashboard** | ![Dashboard](screenshots/02_driver_dashboard.png) |
| **Garage / Upgrades** | ![Garage](screenshots/03_garage_upgrades.png) |
| **Mission 1: Campus Map** | ![Gameplay](screenshots/04_gameplay_map.png) |
| **On the road** | ![Driving](screenshots/05_gameplay_driving.png) |
| **Custom ride** | ![Custom ride](screenshots/06_custom_ride.png) |
| **Special rides** | ![Special rides](screenshots/07_special_rides.png) |
| **Special ride: Rainy Day** | ![Rainy Day](screenshots/08_rainy_day.png) |
| **Special ride: Night at the Halls** | ![Night at the Halls](screenshots/09_night_at_the_halls.png) |

> Press **F12** in-game to save your own screenshots as PNGs in the game folder.

---

## Features

- 2000 x 1500 campus map with 11 road segments and gentle lane keeping
- 45 buildings in 8 colour-coded categories (academic, halls, female halls, gates, utility, service, mosque, monuments)
- Cycle rickshaw drawn in 3D from code: steering front wheel, rolling spokes, folding hood, a driver who pedals and a passenger who rides along
- Realistic driving: it builds up speed, brakes for corners, turns in a curve, leans, slides at turbo speed and rolls to a stop
- 6 special rides that open after the fifth mission, each with its own rules and up to 3 stars: a closing exam gate, a glass of tea that spills, a rainstorm, a race against another driver, a night of load shedding and a convocation tour
- 5 story missions with time limits and extra conditions, plus a custom mission builder with a mini-map picker
- Collisions with buildings and road hazards (potholes, speed breakers); gates, the library and monuments are drivable
- Garage upgrades saved per account: speed, fuel tank, armor, permanent turbo, 5 paint colours
- Synthesized sounds: chain, tyres and a creaking frame while you ride, a rickshaw bell at the pickup, wind and menu sounds, plus streaming background music
- A yellow arrow with the live distance points to the passenger, then to the drop point, where a marker shows the spot
- Menus painted in rickshaw art style (রিকশাচিত্র), with the 5 missions as stops along a road, a garage where you try a paint on before buying it, and Bangla lettering
- Every menu works with the mouse as well as the keyboard, and fits any window, from an upright phone to a 4K screen
- Accounts with saved balance, unlocked missions, high score and upgrades; passwords stored as salted Argon2id hashes
- Pause, help, game-over and mission-complete overlays, and an on-screen Pause button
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
- **Camera:** glides after the rickshaw, looks a little ahead of it and shakes on a hit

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

**Lane keeping** (`Rickshaw::steerToLane`): while you drive along a road, the driver steers gently to its centre line (within 75 units). Diagonals are never corrected, so you can go around a pothole or leave the road. Open ground is slower: 65% of the road speed.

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

**Collision rule:** buildings whose name contains `Gate`, `Library`, `Minar`, `Chattar` or `Square` are passable, so you can drive through the gates, the library area and the monuments. Everything else blocks the rickshaw, and so do the ponds; caught on a corner, the driver steers around it. The rule is `buildCampusWalls` in `src/Campus.cpp`.

### Terrain & decor

- 3 grass zones, 5 ponds/lakes with a shimmer stripe, 2 gardens (Mango, Litchi), 3 play grounds
- 63 trees, 24 lamp posts, 6 benches, 6 flower beds, a zebra crossing
- 4 direction signs ("HALLS ->", "CSE ->", 2 x "LIBRARY ->")
- 9 road hazards: 5 potholes (15 damage) and 4 speed breakers (5 damage), at most one hit per second, and only while moving

---

## The Rickshaw

Driving is in `src/Rickshaw.cpp` / `include/Rickshaw.h`, the drawing in `src/RickshawModel.cpp`.

### Movement

- `W A S D` or arrow keys choose one of 8 directions; the rickshaw steers there in a curve. It slows down for a sharp corner, and the opposite key makes a U-turn
- It takes about a second to reach full speed. When you let go of the keys it rolls to a stop
- Base speed 200 units/s; driving burns 2 fuel/s, rolling burns nothing
- `Left Shift` while driving boosts speed x1.5 and burns an extra 1.5 fuel/s (Shift alone while standing still does nothing)
- Turbo multiplies speed x2.5 while it is active
- A pothole or speed breaker costs 40% of the speed as well as the damage
- The motion is worked out in steps of at most 1/120 s, so it is the same at any frame rate
- The rickshaw stays inside the campus bounds
- At 0 fuel the rickshaw stops until you press `R` (mechanic: full fuel and body)
- Fuel is shown as a percentage of your tank, so an upgraded tank still reads 0-100%
- The world only runs while a mission is on screen; starting any mission puts the rickshaw back at the main gate, repaired

### Looks

- The rickshaw is built from parts placed in 3D (three wheels, painted carriage, folding hood, driver) and projected onto the map, so it looks right from every heading
- The wheels turn with the distance covered, the front wheel and handlebar steer, and the driver pedals only while a drive key is held
- The body leans back when speeding up, forward when braking and outwards in a turn, and it shakes on open ground
- The passenger sits on the back seat with the hood folded back; without one the hood is up
- Dust and wheel marks on open ground, wind streaks while boosting, and a headlight in the afternoon and at night

### Upgrades (bought in the Garage, applied at the start of every mission)

| Upgrade | Levels | Cost (TK) | Effect in game |
|---|---|---|---|
| Faster gears | 0-3 | 300 / 500 / 800 | Speed x `1.0 + 0.15 x level` (up to x1.45) |
| Bigger fuel tank | 0-3 | 200 / 350 / 600 | Tank holds `100 + 50 x level` (up to 250) |
| Stronger body | 0-3 | 250 / 400 / 650 | Damage x `1.0 - 0.20 x level` (down to x0.4), at least 1 per hit |
| Turbo | 0/1 | 1000 | Turbo always on |
| Paint | 5 colours | 150 each | Classic Yellow, Crystal Blue, Racing Red, Royal Gold, Night Shadow |

Separately, pressing `T` during missions 4 and 5 or a custom ride turns turbo on until the next mission starts.

### Damage

`takeDamage` reduces the body's health (never below 0) and notifies the active mission, which is how the "No Damage" condition is tracked. Reaching 0 has no other effect.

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
   - `FUEL_LIMIT`: fails if remaining fuel is below the threshold, as a percentage of your tank
   - `NO_BOOST`: fails if you boosted (`Left Shift` while driving) at any point since the mission started
5. **Success:** the fare is added to your balance, the next mission is unlocked, and the mission-complete panel appears; click **Next ride** or press **Enter** to go on, or **Dashboard** / **Esc** to go back
6. **Failure:** a panel says what went wrong; **Try again** / **R** plays the mission again, **Dashboard** / **Esc** goes back

### The 5 story missions

| # | Rider | Route | Fare | Time | Extra conditions |
|---|---|---|---|---|---|
| 1 | Rahim (CSE Student) | Main Gate -> CSE Building | 50 TK | 60 s | none |
| 2 | Sultana (Library) | CSE -> KUET Library | 75 TK | 50 s | No Damage |
| 3 | Shahid (Student) | Library -> Shaheed Minar | 60 TK | 55 s | Fuel >= 50% |
| 4 | Liton (Hall Student) | Shaheed Minar -> Amar Ekushey Hall | 80 TK | 40 s | No Boost |
| 5 | Gate er Guard | Amar Ekushey Hall -> KUET Main Gate | 150 TK | 70 s | No Damage, Fuel >= 40%, No Boost |

After mission 5 the result panel says "All 5 rides done!"; click **Special rides** or press **Enter** to open them, or go back to the dashboard.

### The 6 special rides (Special rides or `S` on the dashboard)

They open together when all five story missions are done, and can be played in any order. A card before each ride explains its rules. The rules are in `src/SpecialMissions.cpp`, the weather, night and road scenery in `src/Scenery.cpp`.

| # | Ride | What it is about | Fare up to | Time | 3 stars |
|---|---|---|---|---|---|
| 1 | 5 Minutes to the Exam (পরীক্ষার ৫ মিনিট) | Tuhin overslept and forgot the admit card; the exam hall gate closes with the clock | 150 TK | 34 s | Arrive while the gate is a third open |
| 2 | While the Tea Is Hot (গরম চা) | A full glass of tea spills on hard starts, turns, brakes and bumps; what is left sets the tip | 160 TK | 45 s | Bring 85% of the tea |
| 3 | Rainy Day (বৃষ্টির দিন) | Slippery roads and puddles; the ones that bubble hide a pothole, and the third pothole ends the ride | 200 TK | 45 s | Don't hit a pothole |
| 4 | Mama vs Mama (মামা বনাম মামা) | Kuddus Mama races you to every passenger; the first to 3 wins | 240 TK | 150 s | Win 3 to 0 |
| 5 | Night at the Halls (রাতের হল) | Three students, three halls, and the electricity goes off; potholes only show in the headlight | 210 TK | 50 s | No bumps, with time to spare |
| 6 | Convocation VIP (কনভোকেশন) | Take the chief guest to three sights for photos; one pothole or knock ends the tour | 300 TK | 75 s | A third of the time left |

- The fare is added to your balance and the best stars of each ride are saved. The story score, the high score and the unlocked missions don't change
- Speed breakers are harmless when you cross them slowly
- Garage upgrades count, but the turbo stays off and the time of day belongs to the ride

### Custom Mission Builder (Custom ride or `C` on the dashboard)

- A scaled map shows roads, ponds, buildings and the best-known places, with a ring as the marker
- **Click the map** to set the pickup point (snapped to the nearest road), then the destination. Another click moves the destination
- **WASD / arrow keys** move the marker 15 units per press, and **Space** sets a point like a click does
- The destination must be at least 150 units from the pickup point; **Clear both points** or **Backspace** starts over
- The **- / +** buttons or keys change the fare (20-1000 TK, steps of 20); the buttons next to the time or **`[` / `]`** change the time limit (10-300 s, steps of 5)
- **Start ride** or **Enter** starts the ride; **Back**, **Esc** or **C** returns to the dashboard
- Custom rides only have a time limit. They are practice rides: their fare is **not added to your balance**, and they don't unlock missions. After delivering, click Dashboard or press Enter to return to the dashboard.

---

## Account System & Security

Implemented in `src/Auth.cpp`, `src/PasswordHash.cpp` and `src/SafeFile.cpp`.

### Signing in

The login screen has two tabs, **Log in** and **Register**. Click a tab, or switch with the `Left` / `Right` arrow keys.

- **Log in:** type your username and password and click **Log in** or press **Enter**. If there is no account with that name, the game offers to register it (click the link or press **Enter** again) and keeps what you typed. Logging in never creates an account.
- **Register:** choose a username and type the password twice. If the name is taken, the game offers to log in instead.
- **Show** / **Hide** in the password box shows or hides what you typed
- The label at the bottom shows where you are: "Not logged in", "Signing up...", "Signed up", "Logging in..." or "Logged in". The dashboard greets you by name, next to your balance and the **Log out** button.
- New usernames must be **3-20 characters** from `A-Z a-z 0-9 _ . -` (no spaces)

### Save file (`users.txt`, created next to the game on first registration)

One account per line, separated by spaces:

```
username passwordHash earnings unlockedMission highScore speed fuel armor turbo paint specialStars
```

`specialStars` holds the stars of all six special rides in one number (2 bits per ride). Lines without it, from earlier versions, load with no stars.

- **Passwords are never stored.** `passwordHash` is a libsodium `crypto_pwhash_str` string: Argon2id with a unique random salt for every password (libsodium's interactive profile: 2 passes, 64 MiB). Passwords are not printed or logged.
- **Older accounts keep working.** Earlier versions of the game stored passwords in a reversible encoding. Those accounts can still log in, and on their next successful login the password is converted to an Argon2id hash automatically.
- **The upgrade is one-way.** Once an account has been converted, builds of the game from before this change can't read converted accounts (they crash at login or when saving). Keep a copy of `users.txt` before upgrading if you might go back to an old build.
- **Saving is atomic.** The game writes `users.txt.tmp`, flushes it to disk, keeps the previous file as `users.txt.bak`, and then swaps the new file in. A crash or failed write can't leave `users.txt` empty, and if the file can't be read the game skips the save instead of overwriting it.
- Progress is saved when you complete a story mission or a special ride, and after every garage purchase.
- `users.txt`, `users.txt.tmp` and `users.txt.bak` contain private data and are git-ignored. Never commit them.

### Screen flow

| Screen | Purpose |
|---|---|
| `LoginScreen` | Log in and Register tabs |
| `DashboardScreen` | Balance, unlocked missions and high score; the missions as stops on a road (click or `1-5`), Special rides (`S`), Garage (`U`/`G`) and Custom ride (`C`) |
| `SpecialScreen` | The six special rides with their stars (click or `1-6`), locked until all five missions are done |
| `UpgradeScreen` | Garage: price buttons or keys `1-4` for upgrades, colours or keys `5-9` for paint, Back (`Esc`/`Backspace`) |
| `CustomMissionScreen` | The mission builder described above |
| `PlayingScreen` | Marks that a mission is running; the game world is drawn in `src/main.cpp`, the HUD and panels in `src/Hud.cpp` |

---

## Sound

The sounds are worked out from code in `src/SoundSynth.cpp` at start-up and played by `src/SoundManager.cpp`.

- The moving rickshaw is a loop of chain links, tyres on asphalt and a creaking wooden body. It gets faster and louder with the real speed, and quicker still when boosting. Wind joins in above half speed
- One-shot effects: click, success, error, pickup (the rickshaw bell), damage (a thud and a rattle), turbo, mission complete, thunder and a camera shutter
- Rain is a loop that plays only in the Rainy Day ride
- Background music streams from `assets/bg music.mp3` (the game runs silently if it is missing)
- Riding and wind sounds stop when paused, on game over, on overlays and in menus

---

## HUD & UI

- **Top-left panel:** mission number, score, what to do now, the ride's rules (a broken one turns red), fuel and body bars, and a clock that runs from the pickup and turns red for the last 10 seconds
- **Passenger:** until pickup, a yellow arrow at the screen edge shows the way and the distance to a passenger who is off screen
- **Drop point:** a bouncing marker with "Drop here" when on screen; otherwise a yellow arrow at the screen edge with the place and the distance
- **Pause button:** next to the top-left panel while you drive
- **Special rides:** the second bar shows what the ride is about (gate, tea, dry notes, score, students home, photos), passengers talk in speech bubbles, and the tea glass tilts with your driving
- **Panels:** pause menu (`P`/`Esc` or the Pause button), help (`H`), ride done and ride failed; their buttons can be clicked
- The HUD and panels grow with the window (`src/Hud.cpp`)
- **F12** saves `kuet_rickshaw_shot_NN.png` in the game folder, using the next free number

### The rickshaw art look

- The picture behind the login is `assets/images/neon-rickshaw.jpg`. Its middle has no detail, because the login panel always covers it. Without the file the login shows the painted sunset of the other menus
- Everything else is painted from triangles in code: `src/Painter.cpp` has the brushes, `src/RickshawArt.cpp` the lotus borders, hood fringe, peacocks, sunset and icons, and `src/Ui.cpp` the buttons, fields and text
- The colours are the enamel paints of a rickshaw (`Enamel` in `include/RickshawArt.h`)
- SFML can't join Bangla letters, so `tools/make_lettering.py` shapes each phrase beforehand and stores it as one picture in `assets/fonts/RickshawLettering.ttf`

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

1. **Launch** the game and log in, or open the **Register** tab to create an account.
2. On the **Dashboard**, click an unlocked story mission (or press `1`-`5`), **Special rides** (`S`), **Garage** (`U`/`G`) or **Custom ride** (`C`).
3. Follow the yellow arrow to the passenger's beacon and press **Space** to pick them up.
4. Follow the arrow to the drop point before time runs out, while meeting the mission's conditions.
5. Complete missions to earn TK and unlock the next one, then spend TK in the Garage.

### Example: building a custom ride

1. On the Dashboard, click **Custom ride** or press **C**.
2. Click the map to set the pickup point, and click again to set the destination. With the keyboard, move the marker with **WASD**/arrows and press **Space** for each.
3. Adjust the fare and the time with the **-** and **+** buttons, or with **`-`/`+`** and **`[`/`]`**.
4. Click **Start ride** or press **Enter**.

---

## Controls

Menus and panels work with the mouse alone; the keys below do the same.

### Login

| Key | Action |
|---|---|
| Type | Enter username / password |
| `Tab` / `Shift+Tab` | Next / previous field |
| `Left` / `Right` | Log in / Register tab |
| `Backspace` | Delete a character |
| `Enter` | Next field, then log in or create the account |

Username and password need the keyboard; everything else can be clicked.

### Dashboard

| Key | Action |
|---|---|
| `1` - `5` (also on the number pad) | Start an unlocked story mission |
| `S` | Open the special rides |
| `U` / `G` | Open the Garage |
| `C` | Open the Custom Mission Builder |

To switch accounts, click **Log out** at the top.

### Special rides

| Key | Action |
|---|---|
| `1` - `6` (also on the number pad) | Open a ride's card |
| `Enter` | Start the ride from its card |
| `Esc` | Back |

### Garage

| Key | Action |
|---|---|
| `1` / `2` / `3` | Buy the next level of Faster gears / Bigger fuel tank / Stronger body |
| `4` | Buy Turbo |
| `5` - `9` | Buy a paint colour (the one in use is never charged again) |
| `Up` / `Down`, `Enter` | Move the highlight, buy the highlighted item |
| `Esc` / `Backspace` | Back to the Dashboard |

With the mouse, click the price of an upgrade. For paint, click a colour to see it on your rickshaw, then **Paint it**.

### Custom Mission Builder

| Key | Action |
|---|---|
| `W A S D` / arrows | Move the marker |
| `Space` | Set pickup, then destination |
| `Backspace` | Reset both points |
| `-` / `+` | Fare down / up |
| `[` / `]` | Time limit down / up |
| `Enter` | Start the ride |
| `Esc` / `C` | Back to the Dashboard |

### Driving

| Key | Action |
|---|---|
| `W A S D` / arrows | Drive |
| `Left Shift` | Boost while driving (faster, more fuel; counts as "boost" for No Boost missions) |
| `Space` | Pick up the passenger |
| `T` | Turbo (missions 4-5 and custom rides) |
| `R` | Mechanic when out of fuel (full fuel and body); try again after a failed ride |
| `U` | Cycle time of day (morning / afternoon tint / night tint); not in special rides |
| `P` / `Esc`, or click **Pause** | Pause / resume |
| `H` | Show / hide help |
| `B` | Back to the Dashboard (while paused; resets the run) |
| `Q` | Quit (while paused) |
| `Enter` | Continue after a completed mission |
| `Esc` on a result panel | Back to the Dashboard |
| `F12` | Save a screenshot |

---

## Testing

```bash
make test
```

Runs the unit tests in `tests/` (doctest). They need no window or GPU and cover:

- Password hashing, unique salts, legacy-account verification and migration
- The login and register forms, clicks on buttons, and fitting menus to small and very large windows
- Dashboard, garage and mission builder: locked missions, prices, paint, points, fare and time limits
- Username rules, including the old "spaces in usernames" account-overwrite problem
- Atomic saving: backups, failed writes, unreadable or deleted `users.txt`
- Mission rules: timer, drop radius, No Damage / Fuel / No Boost, the mission table, custom rides
- Special rides: a test driver plays all six on the real map, carefully and recklessly; stars, fares, ways to fail, saving and unlocking
- Vehicle stats: fuel tank, damage, armor, repair, turbo
- Map data: buildings, passable buildings, roads, reachable drop points
- Sounds: loops without a seam, effects that start and end in silence and never clip

Tests use temporary files and never touch your `users.txt`. GitHub Actions runs the build, the tests and `make dist` on Windows for every push and pull request.

Gameplay, visuals and audio are checked by hand with the checklist in [docs/TESTING.md](docs/TESTING.md).

---

## Known Limitations

These are known differences between the game's intent and its current behaviour:

- The high score is the total of the current session; the minimap is drawn in world coordinates, so on most screen sizes it sits off the campus and isn't visible.
- `assets/lv1.tmx` is unused.

---

## Project Structure

```
KUET-Rickshaw-Rush/
├── src/
│   ├── main.cpp             # Game loop, world drawing, collisions, screenshots
│   ├── Auth.cpp             # Accounts, and what the menu screens do
│   ├── Screens.cpp          # How the menu screens look
│   ├── SpecialScreen.cpp    # The page with the six special rides
│   ├── SpecialMissions.cpp  # Rules of the special rides
│   ├── Autopilot.cpp        # Drives Kuddus Mama's rickshaw
│   ├── Scenery.cpp          # Rain, night, puddles, exam gate, tea stall, photo stops
│   ├── Hud.cpp              # Ride panel, arrow, pause, help and result panels
│   ├── Ui.cpp               # Buttons, fields, text, mouse clicks, fitting menus to the window
│   ├── RickshawArt.cpp      # Painted plates, lotus, peacocks, sunset, icons
│   ├── Painter.cpp          # Brushes: petals, discs, strokes, rounded plates
│   ├── PasswordHash.cpp     # Argon2id hashing (libsodium) + legacy migration
│   ├── SafeFile.cpp         # Atomic file replace + safe reading
│   ├── Campus.cpp           # Campus map: buildings & road network
│   ├── Rickshaw.cpp         # Player vehicle: movement, dust, stats
│   ├── RickshawModel.cpp    # Draws the rickshaw, driver and passenger
│   ├── Passenger.cpp        # Passengers and pickup
│   ├── Environment.cpp      # Sky / time-of-day layer
│   ├── Constants.cpp        # Global constants
│   ├── SoundSynth.cpp       # Works out the sound effects and loops
│   └── SoundManager.cpp     # Plays sounds and streams the music
├── include/
│   ├── Auth.h               # Screens, user profile, account manager
│   ├── Hud.h, Ui.h, RickshawArt.h, Painter.h
│   ├── PasswordHash.h, SafeFile.h
│   ├── Campus.h             # Campus geometry
│   ├── Missions.h           # PassengerMission, Mission1-5, CustomMission
│   ├── MissionFlow.h        # Mission index guard
│   ├── SpecialMissions.h, Scenery.h, Autopilot.h   # Special rides
│   ├── Rickshaw.h, RickshawModel.h, Passenger.h, Environment.h, Minimap.h
│   ├── GameObject.h / Vehicle.h / Interfaces.h   # Base classes
│   ├── CustomExceptions.h   # Fuel/time checks
│   ├── SoundSynth.h, SoundManager.h
│   └── Constants.h
├── tests/                   # doctest unit tests (doctest.h is vendored, MIT)
├── docs/TESTING.md          # Manual gameplay test checklist
├── assets/
│   ├── fonts/               # Map, menu and Bangla lettering fonts + licences (SIL OFL 1.1)
│   ├── images/              # Neon rickshaw behind the login
│   ├── bg music.mp3         # Background music
│   └── lv1.tmx              # Unused
├── tools/make_lettering.py  # Makes the Bangla lettering font (needed only to change it)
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
- **Hind Siliguri**, **Shrikhand** and the lettering made from **Galada** (`assets/fonts/`): SIL Open Font License 1.1, see `assets/fonts/LICENSE-menu-fonts.txt`
- **doctest** (`tests/doctest.h`): MIT License, see `tests/LICENSE-doctest.txt`
- **SFML** and **libsodium** are linked from MSYS2 packages: zlib/libpng license and ISC license respectively

---

## Acknowledgments

- Built for and inspired by the **Khulna University of Engineering & Technology (KUET)** campus
- Powered by [SFML](https://www.sfml-dev.org/) and [libsodium](https://doc.libsodium.org/)
- Thanks to everyone who play-tested missions and reported bugs

---

<p align="center">Made with a lot of repair rides and cups of cha by the KUET Rickshaw Rush team.</p>
