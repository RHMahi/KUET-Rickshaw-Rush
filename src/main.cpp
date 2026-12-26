
#include <bits/stdc++.h>
#include <SFML/Graphics.hpp>
#include "../include/Constants.h"
#include "../include/Campus.h"
#include "../include/CustomExceptions.h"
#include "../include/Rickshaw.h"
#include "../include/Passenger.h"
#include "../include/Missions.h"
#include "../include/Minimap.h"
#include "../include/Environment.h"
#include "../include/Auth.h"
#include "../include/Ui.h"
#include "../include/Hud.h"
#include "../include/SoundManager.h"
#include "../include/MissionFlow.h"
#include "../include/Scenery.h"
#include "../include/SpecialMissions.h"
using namespace KUET;
using namespace std;

#ifdef __EMSCRIPTEN__
extern "C" double web_hud_zoom();
#endif

// Building structure (shared campus layout from Campus.cpp)
using Building = CampusBuilding;

// Road network segment (matches the drawn roads; shared from Campus.cpp)
using RoadSegment = CampusRoad;

// tree draw
static void drawTree(sf::RenderWindow& w, float x, float y, sf::Color leafCol = sf::Color(34,139,34)) {
    sf::RectangleShape trunk(sf::Vector2f(12.f, 30.f));
    trunk.setFillColor(sf::Color(101,67,33));
    trunk.setPosition(sf::Vector2f(x, y));
    w.draw(trunk);
    sf::CircleShape leaves(22.f);
    leaves.setFillColor(leafCol);
    leaves.setPosition(sf::Vector2f(x - 16.f, y - 30.f));
    w.draw(leaves);
}

// draw playground
static void drawPlayField(sf::RenderWindow& w, float x, float y, float ww, float hh, const std::string& lbl, const sf::Font& font) {
    sf::RectangleShape field(sf::Vector2f(ww, hh));
    field.setFillColor(sf::Color(56, 160, 56, 200));
    field.setOutlineThickness(3);
    field.setOutlineColor(sf::Color(255, 255, 255, 100));
    field.setPosition(sf::Vector2f(x, y));
    w.draw(field);
    sf::Text t(font, lbl, 11);
    t.setFillColor(sf::Color(255,255,200));
    t.setOutlineColor(sf::Color::Black);
    t.setOutlineThickness(1);
    t.setPosition(sf::Vector2f(x + 4.f, y + 4.f));
    w.draw(t);
}

// draw garden zone 
static void drawGarden(sf::RenderWindow& w, float x, float y, float ww, float hh, const std::string& lbl, const sf::Font& font) {
    sf::RectangleShape g(sf::Vector2f(ww, hh));
    g.setFillColor(sf::Color(0, 100, 50, 180));
    g.setOutlineThickness(2);
    g.setOutlineColor(sf::Color(0,180,80,200));
    g.setPosition(sf::Vector2f(x, y));
    w.draw(g);
    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 4; ++j) {
            sf::CircleShape dot(8.f);
            dot.setFillColor(sf::Color(30, 130, 30, 200));
            dot.setPosition(sf::Vector2f(x + 10.f + i * (ww/6.f), y + 8.f + j * (hh/4.f)));
            w.draw(dot);
        }
    sf::Text t(font, lbl, 11);
    t.setFillColor(sf::Color(200,255,150));
    t.setOutlineColor(sf::Color::Black);
    t.setOutlineThickness(1);
    t.setPosition(sf::Vector2f(x + 4.f, y + 4.f));
    w.draw(t);
}

// lamp post with warm light
static void drawLamp(sf::RenderWindow& w, float x, float y, float anim = 0.f, sf::Color lightCol = sf::Color(255, 220, 120)) {
    sf::RectangleShape pole(sf::Vector2f(5, 42));
    pole.setFillColor(sf::Color(45, 45, 50));
    pole.setPosition(sf::Vector2f(x, y));
    w.draw(pole);
    sf::RectangleShape arm(sf::Vector2f(18, 4));
    arm.setFillColor(sf::Color(45, 45, 50));
    arm.setPosition(sf::Vector2f(x - 5, y - 8));
    w.draw(arm);
    sf::CircleShape bulb(5);
    float flicker = 0.8f + 0.2f * std::sin(anim * 6.0f + x);
    bulb.setFillColor(sf::Color((std::uint8_t)(lightCol.r * flicker),
                                (std::uint8_t)(lightCol.g * flicker),
                                (std::uint8_t)(lightCol.b * flicker)));
    bulb.setPosition(sf::Vector2f(x + 6, y - 15));
    w.draw(bulb);
    // faint halo
    sf::CircleShape halo(18);
    halo.setFillColor(sf::Color(255, 220, 120, 25));
    halo.setPosition(sf::Vector2f(x - 11, y - 28));
    w.draw(halo);
}

// park bench
static void drawBench(sf::RenderWindow& w, float x, float y) {
    sf::RectangleShape seat(sf::Vector2f(34, 6));
    seat.setFillColor(sf::Color(139, 95, 40));
    seat.setPosition(sf::Vector2f(x, y));
    w.draw(seat);
    sf::RectangleShape back(sf::Vector2f(34, 8));
    back.setFillColor(sf::Color(120, 80, 35));
    back.setPosition(sf::Vector2f(x, y - 10));
    w.draw(back);
    sf::RectangleShape leg1(sf::Vector2f(4, 8));
    leg1.setFillColor(sf::Color(90, 60, 25));
    leg1.setPosition(sf::Vector2f(x + 2, y + 6));
    w.draw(leg1);
    sf::RectangleShape leg2(sf::Vector2f(4, 8));
    leg2.setFillColor(sf::Color(90, 60, 25));
    leg2.setPosition(sf::Vector2f(x + 28, y + 6));
    w.draw(leg2);
}

// flower bed
static void drawFlowerBed(sf::RenderWindow& w, float x, float y, float ww, float hh) {
    sf::RectangleShape bed(sf::Vector2f(ww, hh));
    bed.setFillColor(sf::Color(101, 67, 33));
    bed.setPosition(sf::Vector2f(x, y));
    w.draw(bed);
    for (int i = 0; i < (int)(ww / 14); ++i)
        for (int j = 0; j < (int)(hh / 14); ++j) {
            static const sf::Color cols[4] = {
                sf::Color(255, 80, 120), sf::Color(120, 200, 80),
                sf::Color(255, 200, 60), sf::Color(180, 120, 255)
            };
            sf::CircleShape fl(3.f);
            fl.setFillColor(cols[(i + j * 3) % 4]);
            fl.setPosition(sf::Vector2f(x + 7.f + i * 14.f, y + 7.f + j * 14.f));
            w.draw(fl);
        }
}

// zebra crossing on a road (rx,ry = top-left of road, horizontal)
static void drawZebraCrossing(sf::RenderWindow& w, float x, float y, float roadH) {
    for (int i = 0; i < 6; ++i) {
        sf::RectangleShape stripe(sf::Vector2f(14, 10));
        stripe.setFillColor(sf::Color(255, 255, 255, 200));
        stripe.setPosition(sf::Vector2f(x + i * 26, y + roadH * 0.3f));
        w.draw(stripe);
    }
}

// sign post
static void drawSignPost(sf::RenderWindow& w, float x, float y, const std::string& txt, const sf::Font& font) {
    sf::RectangleShape pole(sf::Vector2f(4, 30));
    pole.setFillColor(sf::Color(60, 60, 65));
    pole.setPosition(sf::Vector2f(x, y));
    w.draw(pole);
    sf::RectangleShape board(sf::Vector2f(46, 14));
    board.setFillColor(sf::Color(20, 70, 150));
    board.setPosition(sf::Vector2f(x - 8, y - 12));
    w.draw(board);
    sf::Text t(font, txt, 9);
    t.setFillColor(sf::Color::White);
    t.setPosition(sf::Vector2f(x - 4, y - 11));
    w.draw(t);
}

// "Rahim (CSE Student)" is Rahim on the small panels
static std::string shortName(const std::string& name) { return name.substr(0, name.find(" (")); }

// The part of a mission's last words that says what went wrong
static std::string failReason(const std::string& words) {
    const std::string start = "Failed: ", end = " Mission Failed!";
    const std::size_t from = words.rfind(start, 0) == 0 ? start.size() : 0, to = words.find(end);
    return words.substr(from, to == std::string::npos ? to : to - from);
}

int main() {
    std::cout << "\n========== KUET RICKSHAW RUSH STARTING ==========\n";
    std::cout << "Initializing game...\n";
    
    const int   WINDOW_WIDTH  = sf::VideoMode::getDesktopMode().size.x - 100;
const int   WINDOW_HEIGHT = sf::VideoMode::getDesktopMode().size.y - 100;
    const float WORLD_WIDTH   = 2000.f;
    const float WORLD_HEIGHT  = 1500.f;

    sf::ContextSettings smoothEdges;
    smoothEdges.antiAliasingLevel = 4;   // SFML picks the nearest level the PC supports
    sf::RenderWindow window(
        sf::VideoMode(sf::Vector2u(WINDOW_WIDTH, WINDOW_HEIGHT)),
        "KUET Rickshaw Rush - Full Campus Map",
        sf::Style::Default, sf::State::Windowed, smoothEdges);
    window.setFramerateLimit(60);
    std::cout << "[OK] Window created: " << WINDOW_WIDTH << "x" << WINDOW_HEIGHT << "\n";
    SoundManager::init();
    std::cout << "[OK] Sound system initialized\n";

    if (SoundManager::startMusic("assets/bg music.mp3"))
        std::cout << "[OK] Background music loaded: assets/bg music.mp3\n";
    else
        std::cout << "[WARN] Background music could not be loaded\n";

    sf::View camera(sf::FloatRect(sf::Vector2f(0, 0),
                                  sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT)));
    sf::Vector2f cameraLead;    // how far the camera looks ahead of the rickshaw

    // Font
    sf::Font font;
    std::vector<std::string> fontPaths = {
        "assets/fonts/LiberationSans-Regular.ttf",  // bundled, SIL Open Font License
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/seguiemj.ttf"
    };
    bool fontLoaded = false;
    for (const auto& p : fontPaths) {
        if (font.openFromFile(p)) { 
            fontLoaded = true; 
            std::cout << "[OK] Font loaded: " << p << "\n";
            break; 
        }
    }
    if (!fontLoaded) { 
        std::cerr << "[ERROR] No font found!\n"; 
        return -1; 
    }
    Ui::loadFonts(font);     // the menus have their own; this one labels the campus
    Environment env;
    env.setTime(0);
    ScreenState* currentState = new LoginScreen();

    // ── Player start Kuet main gate
    Rickshaw* player = new Rickshaw(1805.f, 1370.f);
    std::cout << "[OK] Player created at (1805, 1370)\n";

    // Apply saved garage upgrades (paint, speed, fuel tank, armor, permanent turbo)
    auto applyUpgradesToPlayer = [&]() {
        UserProfile& up = AuthManager::getCurrentUser();
        player->applyPaint(up.getPaintIndex());
        player->setSpeedMult(1.0f + up.getSpeedUpgrade() * 0.15f);
        player->setMaxFuel(100.0f + up.getFuelUpgrade() * 50.0f);
        player->setArmorMult(1.0f - up.getArmorUpgrade() * 0.20f);
        player->setTurbo(up.getTurboUpgrade() > 0);
        player->refillFuel();  // fill to the (possibly larger) upgraded tank
    };

//Buildings (layout shared with the Custom Mission builder via Campus.cpp)
    vector<Building> buildings = buildCampusBuildings();
    cout << "[OK] " << buildings.size() << " buildings loaded\n";

    // Road network (shared with the Custom Mission builder; must match the draw loop)
    vector<RoadSegment> roads = buildCampusRoads();
    player->setRoads(roads);
    cout << "[OK] " << roads.size() << " road segments loaded\n";

    // Minimap
    vector<MinimapBuilding> minimapBuildings;
    for (const auto& b : buildings)
        minimapBuildings.push_back({b.name, b.x, b.y, b.width, b.height, b.color});

    Minimap minimap(WORLD_WIDTH, WORLD_HEIGHT, WINDOW_WIDTH, WINDOW_HEIGHT, font);
    minimap.updateBuildings(minimapBuildings);
    cout << "[OK] Minimap initialized\n";

  
    // PONDS implement
  
    vector<CampusPond> ponds = buildCampusPonds();
    const vector<sf::FloatRect> walls = buildCampusWalls();
    cout << "[OK] " << ponds.size() << " ponds loaded\n";

  
    // OBSTACLES
  
    const vector<CampusHazard> obstacles = buildCampusHazards();
    cout << "[OK] " << obstacles.size() << " obstacles loaded\n";


    // PASSENGERS (pickup locations) 
  
    vector<Passenger*> passengers;
    
    passengers.push_back(new Passenger(1805, 1370, "Rahim (CSE)", "CSE Building", 50));
   
    passengers.push_back(new Passenger(948, 840, "Sultana (Lib)", "KUET Library", 75));
    
    passengers.push_back(new Passenger(1120, 175, "Shahid (Student)", "Shaheed Minar", 60));
    
    passengers.push_back(new Passenger(1390, 1170, "Liton (Hall)", "Amar Ekushey Hall", 80));

    passengers.push_back(new Passenger(680, 1275, "Gate er Guard", "KUET Main Gate", 150));

    for (int i = 0; i < (int)passengers.size(); i++)
        passengers[i]->setMissionId(i);
    cout << "[OK] " << passengers.size() << " passengers loaded\n";

  
    // MISSIONS
  
    vector<PassengerMission*> missions;
    missions.push_back(new Mission1());
    missions.push_back(new Mission2());
    missions.push_back(new Mission3());
    missions.push_back(new Mission4());
    missions.push_back(new Mission5());
    cout << "[OK] 5 missions loaded\n";

    int  currentMissionIdx    = 0;
    bool waitingForNextMission = false;
    bool isCustomMission      = false;
    PassengerMission* customMission   = nullptr;
    Passenger*        customPassenger = nullptr;
    unique_ptr<SpecialMission> special;       // the special ride being played, if any
    vector<CampusHazard> specialHazards;      // everything on the road during it
    bool briefing = false;                    // its panel is shown before it starts
    bool newRecord = false;                   // it ended with more stars than ever before
    applyUpgradesToPlayer();

    // The mission on screen: a special ride, a player-built one or a story mission
    auto missionNow = [&]() -> PassengerMission* {
        if (special) return special.get();
        if (isCustomMission) return customMission;
        return currentMissionIdx >= 0 && currentMissionIdx < (int)missions.size() ? missions[currentMissionIdx] : nullptr;
    };
    missions[currentMissionIdx]->Start(player);
    cout << "[OK] Mission " << currentMissionIdx+1 << " started: " 
              << missions[currentMissionIdx]->getPassengerName() << "\n";

    player->setDamageCallback([&](int dmg) {
        PassengerMission* ac = missionNow();
        if (ac && !waitingForNextMission) ac->recordDamage(dmg);
    });
    player->setBoostCallback([&]() {
        PassengerMission* ac = missionNow();
        if (ac && !waitingForNextMission) ac->recordBoost();
    });

    

  
    // TREE POSITIONS
  
    vector<sf::Vector2f> treePosns;
    for (float x = 430; x < 1760; x += 120) treePosns.push_back({x, 80});
    for (float y = 120; y < 1370; y += 120) treePosns.push_back({1870, y});
    for (float x = 430; x < 1800; x += 130) treePosns.push_back({x, 1370});
    for (float y = 80; y < 1440; y += 130) treePosns.push_back({415, y});
    for (float x = 630; x < 1400; x += 160) {
        treePosns.push_back({x, 845});
        treePosns.push_back({x, 795});
    }
    for (float x = 1460; x < 1740; x += 80) {
        treePosns.push_back({x,  70});
        treePosns.push_back({x, 230});
    }
    cout << "[OK] " << treePosns.size() << " trees positioned\n";

    // DECORATIVE ELEMENTS (lamps / benches / flower beds / signs)
    vector<sf::Vector2f> lampPosns = {
        { 470,  1400}, { 620, 1400}, { 920, 1400}, {1160, 1400}, {1580, 1400}, {1740, 1400},
        { 420,   90},  { 680,  90},  { 980,  90},  {1280,  90},  {1500,  90},  {1760,  90},
        { 400,  480},  { 400,  700}, { 620,  850}, { 780,  850}, {1040,  380}, {1200,  900},
        { 600, 1260},  { 980, 1260}, {1380,  600}, {1380, 1000}, {1640, 1300}, {1900,  300},
    };
    vector<sf::Vector2f> benchPosns = {
        { 470, 1360}, { 700, 1230}, {1390, 1160}, {430, 520}, {1010, 800}, {1460, 350},
    };
    vector<sf::Vector2f> flowerPosns = {
        { 424,  300}, { 424,  520}, {1250, 1080}, {1470, 1100}, { 500, 1210}, { 950, 1015},
    };
    vector<std::pair<sf::Vector2f, std::string>> signPosns = {
        {{ 428, 1180}, "HALLS ->"},
        {{ 620,  800}, "CSE ->"},
        {{1030,  575}, "LIBRARY ->"},
        {{1380,  350}, "LIBRARY ->"},
    };
    cout << "[OK] " << lampPosns.size() << " lamps, " << benchPosns.size()
         << " benches, " << flowerPosns.size() << " flower beds positioned\n";

  
    // GAME LOOP SETUP
  
    sf::Clock clock;
    bool  isGameOver    = false;
    int   totalScore    = 0;
    float lastDamageTime = 0.f;
    float worldAnimTimer = 0.f;
    float fpsTimer = 0.f;
    int frameCount = 0;
    bool  paused    = false;     // P/Esc pause menu
    bool  helpOpen  = false;     // H help / controls overlay
    bool  backToDashboard = false;
    bool  toSpecials = false;    // leave for the special rides instead

    // Where the mouse was last seen (window pixels), and the pointer shape
    optional<sf::Vector2i> mousePixel;
    const auto arrowCursor = sf::Cursor::createFromSystem(sf::Cursor::Type::Arrow);
    const auto handCursor  = sf::Cursor::createFromSystem(sf::Cursor::Type::Hand);
    bool handShown = false;

    // The view the current screen is drawn in: menus fit themselves to the window,
    // the HUD and the panels over the game are set by Hud.
    auto screenView = [&]() {
        if (auto* playing = dynamic_cast<PlayingScreen*>(currentState)) return playing->getPanelView();
        return Ui::fitView(window.getSize(), currentState->neededSize(window.getSize()));
    };
    // Larger windows get a larger HUD
    const float hudZoom = std::clamp(WINDOW_HEIGHT / 900.f, 1.f, 2.f);
    float resultTime = 0.f;      // since the ride ended
    const float FADE_TIME = 0.2f;
    float fadeLeft = 0.f;        // a new screen fades in from dark
    auto showScreen = [&](ScreenState* next) {
        delete currentState;
        currentState = next;
        fadeLeft = FADE_TIME;
        cout << "[SCREEN] " << currentState->name() << "\n";
        // Buttons light up under a mouse that hasn't moved since the last screen
        if (mousePixel)
            currentState->handleInput(Ui::toView(sf::Event::MouseMoved{*mousePixel}, window, screenView()));
    };

    // What the panels over the game do, whether by key or by click
    auto setPaused = [&](bool on) {
        paused = on;
        helpOpen = false;
        SoundManager::play(SFX::Click);
        cout << (paused ? "[PAUSE] Game paused (P/Esc to resume)\n" : "[PAUSE] Game resumed\n");
    };
    auto setHelpOpen = [&](bool on) {
        helpOpen = on;
        SoundManager::play(SFX::Click);
        cout << (helpOpen ? "[HELP] Controls shown (H to close)\n" : "[HELP] Controls hidden\n");
    };
    auto leaveMission = [&]() {
        SoundManager::play(SFX::Click);
        backToDashboard = true;
        cout << "[MENU] Returning to Dashboard...\n";
    };
    auto openSpecials = [&]() {
        leaveMission();
        toSpecials = true;
    };
    auto nextMission = [&]() {
        waitingForNextMission = false;
        player->stop();
        currentMissionIdx++;
        missions[currentMissionIdx]->Start(player);
        SoundManager::play(SFX::Click);
        cout << "[MISSION] Starting mission " << currentMissionIdx+1 
                  << ": " << missions[currentMissionIdx]->getPassengerName() << "\n";
    };
    auto isLastMission = [&]() { return currentMissionIdx + 1 == (int)missions.size(); };
    auto startSpecial = [&]() {
        briefing = false;
        special->Start(player);
        SoundManager::play(SFX::Click);
        cout << "[MISSION] Special ride " << (int)special->ride + 1 << ": " << specialInfo(special->ride).name << "\n";
    };
    auto canRetry = [&]() {
        if (special) return true;
        return isCustomMission ? (customMission && customPassenger)
                               : isStoryMissionIndex(currentMissionIdx, missions.size());
    };
    auto retryMission = [&]() {
        isGameOver = false;
        waitingForNextMission = false;
        player->stop();
        Mechanic::repair(*player);
        if (special) return startSpecial();
        SoundManager::play(SFX::Click);
        if (isCustomMission) {
            customMission->Start(player);
            customPassenger->reset();
            cout << "[CUSTOM] Custom mission started again\n";
        } else {
            missions[currentMissionIdx]->Start(player);
            passengers[currentMissionIdx]->reset();
            cout << "[MISSION] Retrying mission " << currentMissionIdx+1 << "\n";
        }
    };

    cout << "\n========== GAME STARTED! ==========\n";
    cout << "Controls: WASD=Move | Shift=Boost | SPACE=Pickup | ENTER=Next | R=Repair | P=Pause | H=Help\n\n";

    
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        // A stalled frame (window dragged, PC busy) must not teleport the rickshaw
        // through buildings or skip the mission timer ahead. 60 FPS is unaffected.
        if (dt > 0.1f) dt = 0.1f;
        worldAnimTimer += dt;
        lastDamageTime += dt;
        
        fpsTimer += dt;
        frameCount++;
        if (fpsTimer >= 1.0f) {
            // cout << "FPS: " << frameCount << "\n";  testing
            fpsTimer = 0.f;
            frameCount = 0;
        }

       //Events
while (const optional<sf::Event> ev = window.pollEvent()) {
        if (ev->is<sf::Event::Closed>()) {
            cout << "[INFO] Window closed by user\n";
            window.close();
        }

        
        if (const auto* moved = ev->getIf<sf::Event::MouseMoved>()) mousePixel = moved->position;
        else if (const auto* down = ev->getIf<sf::Event::MouseButtonPressed>()) mousePixel = down->position;
        else if (ev->is<sf::Event::MouseLeft>()) mousePixel.reset();

        ScreenState* nextState = currentState->handleInput(Ui::toView(*ev, window, screenView()));
       // State change handle kora (main loop er vitore)
        if (nextState != currentState) {
            // Check korchi jodi notun state ta PlayingScreen hoy
            if (auto* ps = dynamic_cast<PlayingScreen*>(nextState)) {
                // Game er state reset kore dilam jate fresh bhabe shuru hoy
                isGameOver = false;
                waitingForNextMission = false;
                paused = false;
                helpOpen = false;
                // Every mission starts from the main gate with a fresh rickshaw
                // and all story passengers back at their pickup spots.
                player->placeAt(1805.f, 1370.f);
                cameraLead = {0.f, 0.f};
                for (auto& pc : passengers) pc->reset();
                Mechanic::repair(*player);
                applyUpgradesToPlayer();

                if (ps->getSpecial()) {
                    // A special ride brings its own weather and has no turbo; the
                    // rest of the garage's upgrades count
                    currentMissionIdx = -1;
                    isCustomMission = false;
                    special = makeSpecial(*ps->getSpecial(), AuthManager::getCurrentUser().getPaintIndex());
                    specialHazards = obstacles;
                    specialHazards.insert(specialHazards.end(), special->hazards().begin(), special->hazards().end());
                    special->Start(player);
                    player->setTurbo(false);
                    player->setGrip(special->rain() > 0.f ? 0.4f : 1.f);
                    player->keepHoodUp(special->rain() > 0.f);
                    env.setTime(special->darkness() > 0.f ? 2 : 0);
                    briefing = true;
                    cout << "[BRIEFING] Special ride " << (int)special->ride + 1 << ": " << specialInfo(special->ride).name << "\n";
                } else if (ps->isCustomMission()) {
                    // Custom mission zeemon pickup + destination dashboard theke bachano hoyeche
                    currentMissionIdx = -1;
                    isCustomMission = true;
                    delete customPassenger;
                    delete customMission;
                    customMission = new CustomMission(
                        ps->getCustomPickupX(), ps->getCustomPickupY(),
                        ps->getCustomDestX(), ps->getCustomDestY(),
                        ps->getCustomFare(), ps->getCustomTime(),
                        "Custom Rider", "Custom Drop");
                    customPassenger = new Passenger(
                        ps->getCustomPickupX(), ps->getCustomPickupY(),
                        "Custom Rider", "Custom Drop", ps->getCustomFare());
                    customPassenger->setMissionId(-1);
                    customMission->Start(player);
                    auto* cmPtr = static_cast<CustomMission*>(customMission);
                    cout << "[CUSTOM] Custom mission started: pickup ("
                              << (int)cmPtr->getPickupX() << ", "
                              << (int)cmPtr->getPickupY() << ") -> drop ("
                              << (int)customMission->getTargetX() << ", "
                              << (int)customMission->getTargetY() << ") | fare "
                              << customMission->getFareReward() << " TK | "
                              << (int)customMission->getTimeLimit() << "s\n";
                } else {
                    // User dashboard theke je mission select koreche sheta main game e set kore dilam
                    currentMissionIdx = ps->getSelectedMission();
                    isCustomMission = false;
                    missions[currentMissionIdx]->Start(player); 
                    cout << "[MISSION] Dashboard theke mission " << currentMissionIdx+1 << " start holo!\n";
                }
            }
            showScreen(nextState);
        }

    // Buttons and keys of the panels over the game
    if (auto* playing = dynamic_cast<PlayingScreen*>(currentState)) {
        using Key = sf::Keyboard::Key;
        const auto* pressed = ev->getIf<sf::Event::KeyPressed>();
        auto key = [&](Key k) { return pressed && pressed->code == k; };
        auto clicked = [&](PanelButton b) { return playing->wasClicked(b); };

        if (briefing) {
            if (key(Key::Enter) || key(Key::Space) || clicked(PanelButton::StartRide)) startSpecial();
            else if (key(Key::Escape) || clicked(PanelButton::Specials)) openSpecials();
        } else if (special && (isGameOver || waitingForNextMission)) {
            if (key(Key::R) || clicked(PanelButton::Retry)) retryMission();
            else if (key(Key::Enter) || clicked(PanelButton::Specials)) openSpecials();
            else if (key(Key::Escape) || clicked(PanelButton::Dashboard)) leaveMission();
        } else if (isGameOver) {
            if (canRetry() && (key(Key::R) || clicked(PanelButton::Retry))) retryMission();
            else if (key(Key::Escape) || clicked(PanelButton::Dashboard)) leaveMission();
        } else if (waitingForNextMission) {
            if (key(Key::Escape) || clicked(PanelButton::Dashboard)) leaveMission();
            else if (key(Key::Enter) || clicked(PanelButton::Next) || clicked(PanelButton::Specials)) {
                // Custom missions are one-shot rides: head back to the Dashboard
                if (isCustomMission) leaveMission();
                else if (isLastMission()) openSpecials();
                else nextMission();
            }
        } else {
            if (key(Key::P) || key(Key::Escape) || clicked(PanelButton::Pause) || clicked(PanelButton::Resume))
                setPaused(!paused);
            else if (key(Key::H) || clicked(PanelButton::Help) || clicked(PanelButton::CloseHelp))
                setHelpOpen(!helpOpen);
            // Only while paused, so they can't be pressed by accident
            else if (paused && (key(Key::B) || clicked(PanelButton::Dashboard))) leaveMission();
            else if (paused && (key(Key::Q) || clicked(PanelButton::Quit))) window.close();
        }
    }

    if (const auto* kp = ev->getIf<sf::Event::KeyPressed>()) {
        // Determine if we are inside an active mission (PlayingScreen)
        bool isPlayingNow = (dynamic_cast<PlayingScreen*>(currentState) != nullptr);

        // F12 = take a screenshot (saved as PNG in the game folder)
        if (kp->code == sf::Keyboard::Key::F12) {
            static int shotCount = 0;
            sf::Vector2u wSize = window.getSize();
            sf::Image blank(wSize, sf::Color::Black);
            sf::Texture snap;
            (void)snap.loadFromImage(blank);   // establish dimensions
            snap.update(window);               // copy current back buffer
            // Use the next free number so screenshots from earlier runs aren't overwritten
            std::string fname;
            do {
                shotCount++;
                std::string nn = shotCount < 10 ? "0" + std::to_string(shotCount) : std::to_string(shotCount);
                fname = "kuet_rickshaw_shot_" + nn + ".png";
            } while (std::ifstream(fname).good());
            if (snap.copyToImage().saveToFile(fname))
                std::cout << "[SHOT] Saved " << fname << "\n";
            else
                std::cout << "[SHOT] FAILED to save " << fname << "\n";
        }

        // Turbo (Mission 4+ or any custom mission)
        if (isPlayingNow && kp->code == sf::Keyboard::Key::T && (currentMissionIdx >= 3 || isCustomMission)) {
            *player = *player + "Turbo";
            SoundManager::play(SFX::Turbo);
            cout << "[ACTION] Turbo activated!\n";
        }
        
        // U key to change time 
        if (isPlayingNow && !special && kp->code == sf::Keyboard::Key::U) {
            int timeMode = (env.getCurrentTime() + 1) % 3;
            env.setTime(timeMode);
            SoundManager::play(SFX::Click);
            cout << "[TIME] Changed to mode: " << timeMode 
                      << " (0=Morning, 1=Afternoon, 2=Night)\n";
        }
    }
}

        // Back to Dashboard from the pause menu or a result panel
        if (backToDashboard) {
            if (isCustomMission) {
                delete customPassenger;
                delete customMission;
                customPassenger = nullptr;
                customMission = nullptr;
            }
            if (special) {
                special.reset();
                player->setGrip(1.f);
                player->keepHoodUp(false);
                env.setTime(0);
                SoundManager::setRain(false);
            }
            for (auto& pc : passengers) pc->reset();
            paused = false;
            helpOpen = false;
            briefing = false;
            backToDashboard = false;
            isGameOver = false;
            waitingForNextMission = false;
            currentMissionIdx = 0;
            isCustomMission = false;
            totalScore = 0;
            player->placeAt(1805.f, 1370.f);
            Mechanic::repair(*player);
            if (toSpecials) {
                showScreen(new SpecialScreen());
                cout << "[MENU] Special rides. Pick one (1-6), or press Esc for the Dashboard.\n";
            } else {
                showScreen(new DashboardScreen());
                cout << "[MENU] Back at Dashboard. Pick a mission (1-5), press C for a custom mission, or open the Garage (U).\n";
            }
            toSpecials = false;
        }

        // Steps that take time, such as logging in
        ScreenState* updated = currentState->update(dt);
        if (updated != currentState) showScreen(updated);

        // Active mission/passenger: a story mission, a special ride, or a player-built custom mission.
        // Picked after the events above: Enter moves on to the next mission, and using
        // the finished one for the rest of the frame would complete the new one too.
        PassengerMission* activeMission = nullptr;
        Passenger* activePassenger = nullptr;
        if (special) {
            activeMission = special.get();
            activePassenger = &special->person();
        } else if (isCustomMission && customMission && customPassenger) {
            activeMission = customMission;
            activePassenger = customPassenger;
        } else if (currentMissionIdx >= 0 && currentMissionIdx < (int)missions.size()) {
            activeMission = missions[currentMissionIdx];
            if (currentMissionIdx < (int)passengers.size())
                activePassenger = passengers[currentMissionIdx];
        }

        // Logic
        // Only simulate while a mission is on screen: menus must not drive the
        // hidden rickshaw, burn fuel or pick up passengers.
        bool inMission = (dynamic_cast<PlayingScreen*>(currentState) != nullptr);
        bool simulating = inMission && !paused && !isGameOver && !waitingForNextMission && !briefing
                          && activeMission && activePassenger;
        if (!simulating) {
            // Menus, pause and result panels: no engine or wind noise
            SoundManager::setEngine(0.0f, false);
            SoundManager::stopWind();
        }
        if (special) SoundManager::setRain(special->rain() > 0.f && !paused);
        if (simulating) {

            // Engine / ambient sound follows the real speed, so it fades as the rickshaw rolls out
            {
                float speedFrac = player->getSpeedFraction();
                SoundManager::setEngine(speedFrac, player->isBoosting());
                // wind layer audible only at speed
                if (speedFrac > 0.5f) SoundManager::startWind();
                else SoundManager::stopWind();
            }
            
            // 1. Exception check (try-catch )
            bool outOfFuel = GameExceptionHandler::checkFuelError(player->getFuel());
            bool timeOut = GameExceptionHandler::checkTimeError(activeMission->getStatus());

            if (outOfFuel) {
                // outoffuel-> Repair (the ride panel asks for it)
                player->stop();
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R)) {
                    Mechanic::repair(*player);
                    cout << "[REPAIR] Rickshaw repaired! Fuel: 100% | Health: 100%\n";
                }
            } 
            else if (timeOut) {
                //timeup->gameover
                isGameOver = true;
            } 
else {
                if (special && special->isHeld()) player->drive(dt, {}, false);
                else player->update(dt);
                env.update(dt);

                // Building and pond collision (gates, libraries, and open plazas are passable)
                const float speedBefore = player->getSpeed();
                for (const auto& wall : walls) player->pushOutOf(wall);
                if (special && speedBefore - player->getSpeed() > SpecialMission::HardKnock) {
                    SoundManager::play(SFX::Damage);
                    special->knocked();
                }

                sf::FloatRect pb = player->getBounds();

                // Special rides count the wheels, and forgive a slow roll over a speed breaker
                if (special) {
                    const CampusHazard* hit = lastDamageTime > 1.0f ? hazardUnder(*player, specialHazards, SpecialMission::GentleSpeed) : nullptr;
                    if (hit) {
                        player->takeDamage(hit->damage);
                        player->hitBump();
                        lastDamageTime = 0.f;
                        SoundManager::play(SFX::Damage);
                        special->bumped(*hit);
                    }
                }

                // Obstacle collision
                else for (const auto& obs : obstacles) {
                    const sf::FloatRect ob = obs.area();
                    // Only wheels that roll over it take the hit, not a parked rickshaw
                    if (pb.findIntersection(ob) && lastDamageTime > 1.0f && player->getSpeed() > 30.f) {
                        player->takeDamage(obs.damage);
                        player->hitBump();
                        lastDamageTime = 0.f;
                        SoundManager::play(SFX::Damage);
                        cout << "[DAMAGE] Hit " << (obs.kind == CampusHazard::Kind::Pothole ? "pothole" : "speed_breaker") << "! Health: " 
                                  << player->getHealth() << "% | Damage: " << obs.damage << "\n";
                    }
                }

                // Passenger pickup
                PassengerMission* cm  = activeMission;
                Passenger* cp  = activePassenger;
                if (special) {
                    for (Passenger* person : special->people()) person->update(dt);
                } else {
                    cp->update(dt);   // advances the waiting passenger's idle/wave animation
                }
                if (!cm->isPassengerPicked() && !cp->isPicked()) {
                    cp->update(player);
                    if (cp->isPicked()) {
                        cm->setPassengerPicked();
                        SoundManager::play(SFX::Pickup);
                        cout << "[PICKUP] " << cp->getPassengerName() 
                                  << " picked up! Time started: " << (int)cm->getTimeLeft() << "s\n";
                    }
                }

                cm->Update(dt, player);

                if (special) {
                    using Cue = SpecialMission::Cue;
                    for (Cue cue : special->takeCues())
                        SoundManager::play(cue == Cue::Good ? SFX::Success : cue == Cue::Bad ? SFX::Error : cue == Cue::Bell ? SFX::Pickup
                                         : cue == Cue::Photo ? SFX::Camera : SFX::Thunder);
                    const string name = "Special ride " + to_string((int)special->ride + 1);
                    if (special->isMissionCompletedFlag()) {
                        waitingForNextMission = true;
                        SoundManager::play(SFX::Complete);
                        newRecord = special->stars() > AuthManager::getCurrentUser().getStars(special->ride);
                        AuthManager::saveSpecialRide(special->ride, special->stars(), special->getFareReward());
                        cout << "[COMPLETE] " << name << " done! +" << special->getFareReward() << " TK | Stars: " << special->stars() << "\n";
                    } else if (special->getStatus() == 3) {
                        isGameOver = true;
                        SoundManager::play(SFX::Error);
                        cout << "[FAILED] " << name << " failed! " << failReason(special->getDialogue()) << "\n";
                    }
                } else if (cm->isMissionCompletedFlag() && !waitingForNextMission) {
                    waitingForNextMission = true;
                    totalScore += cm->getFareReward();
                    SoundManager::play(SFX::Complete);
                    
                    // Score & Progress Save
                    int rewardAmount = cm->getFareReward(); 
                    if (!isCustomMission) {
                        int highestUnlocked = currentMissionIdx + 2; 
                        AuthManager::saveProgress(rewardAmount, highestUnlocked, totalScore);
                    }

                    if (isCustomMission)
                        cout << "[COMPLETE] Custom ride done! +" 
                                  << rewardAmount << " TK | Total Score: " << totalScore << "\n";
                    else
                        cout << "[COMPLETE] Mission " << currentMissionIdx+1 << " completed! +" 
                                  << rewardAmount << " TK | Total Score: " << totalScore
                                  << " | Time: " << std::round((cm->getTimeLimit() - cm->getTimeLeft()) * 100.f) / 100.f << "s\n";
                }
                
                if (!special && cm->getStatus() == 3) {
                    isGameOver = true;
                    if (isCustomMission)
                        cout << "[FAILED] Custom ride failed! Game Over!\n";
                    else
                        cout << "[FAILED] Mission " << currentMissionIdx+1 << " failed! Game Over!\n";
                }
            }
        }
        // Camera
        if (!waitingForNextMission && !isGameOver) {
            // Glides after the rickshaw and looks a little ahead of it
            sf::Vector2f ahead = player->getVelocity() * 0.3f;
            if (ahead.length() > 90.f) ahead *= 90.f / ahead.length();
            cameraLead += (ahead - cameraLead) * (1.f - std::exp(-3.f * dt));
            camera.setCenter(sf::Vector2f(player->getX(), player->getY()) + cameraLead + player->getShake());
        }
        window.setView(camera);

                      
        // DRAWING
       
        window.clear(sf::Color(34, 139, 34));

        
        auto* playingScreen = dynamic_cast<PlayingScreen*>(currentState);
        bool isPlaying = (playingScreen != nullptr);

        if (isPlaying) {
            playingScreen->panelButtons().clear();

            //draw map
            env.draw(window);

            // 1. CAMPUS PERIMETER FILL
            sf::RectangleShape campusBg(sf::Vector2f(WORLD_WIDTH, WORLD_HEIGHT));
            campusBg.setFillColor(sf::Color(210, 200, 170));
            campusBg.setPosition(sf::Vector2f(0, 0));
            window.draw(campusBg);

            // 2. GRASS ZONES
            sf::RectangleShape greenZone(sf::Vector2f(395, 1500));
            greenZone.setFillColor(sf::Color(60, 160, 60, 180));
            greenZone.setPosition(sf::Vector2f(0, 0));
            window.draw(greenZone);

            sf::RectangleShape topGreen(sf::Vector2f(WORLD_WIDTH, 95));
            topGreen.setFillColor(sf::Color(60, 160, 60, 180));
            topGreen.setPosition(sf::Vector2f(0, 0));
            window.draw(topGreen);

            sf::RectangleShape rightGreen(sf::Vector2f(130, WORLD_HEIGHT));
            rightGreen.setFillColor(sf::Color(60, 160, 60, 180));
            rightGreen.setPosition(sf::Vector2f(1870, 0));
            window.draw(rightGreen);

            // 3. GARDENS
            drawGarden(window, 1455, 50, 285, 175, "Mango Garden", font);
            drawGarden(window, 1275, 330, 140, 135, "Litchi Garden", font);

            // 4. PLAY GROUNDS
            drawPlayField(window, 545, 100, 290, 230, "Play Ground", font);
            drawPlayField(window, 255, 625, 190, 235, "Play Ground", font);
            drawPlayField(window, 1425, 940, 290, 205, "Play Ground", font);

            // 5. PONDS
            for (const auto& p : ponds) {
                sf::RectangleShape water(sf::Vector2f(p.width, p.height));
                water.setFillColor(sf::Color(30, 144, 255, 195));
                water.setOutlineThickness(3.5f);
                water.setOutlineColor(sf::Color(105, 105, 105));
                water.setPosition(sf::Vector2f(p.x, p.y));
                window.draw(water);

                sf::RectangleShape shimmer(sf::Vector2f(p.width * 0.6f, 6.f));
                shimmer.setFillColor(sf::Color(180, 230, 255, 120));
                shimmer.setPosition(sf::Vector2f(p.x + p.width * 0.2f, p.y + 12.f));
                window.draw(shimmer);

                sf::Text wLbl(font, p.label, 11);
                wLbl.setFillColor(sf::Color(0, 100, 200));
                wLbl.setOutlineColor(sf::Color::White);
                wLbl.setOutlineThickness(1);
                wLbl.setPosition(sf::Vector2f(p.x + 4.f, p.y + 4.f));
                window.draw(wLbl);
            }

            // 6. ROAD NETWORK
            const sf::Color roadCol(70, 70, 70);
            const sf::Color laneCol(255, 255, 255, 160);

            auto drawHRoad = [&](float rx, float ry, float rw, float rh) {
                sf::RectangleShape r(sf::Vector2f(rw, rh));
                r.setFillColor(roadCol);
                r.setPosition(sf::Vector2f(rx, ry));
                window.draw(r);
                for (float x = rx; x < rx + rw; x += 80.f) {
                    sf::RectangleShape dash(sf::Vector2f(40.f, 4.f));
                    dash.setFillColor(laneCol);
                    dash.setPosition(sf::Vector2f(x, ry + rh * 0.5f - 2.f));
                    window.draw(dash);
                }
            };
            auto drawVRoad = [&](float rx, float ry, float rw, float rh) {
                sf::RectangleShape r(sf::Vector2f(rw, rh));
                r.setFillColor(roadCol);
                r.setPosition(sf::Vector2f(rx, ry));
                window.draw(r);
                for (float y = ry; y < ry + rh; y += 80.f) {
                    sf::RectangleShape dash(sf::Vector2f(4.f, 40.f));
                    dash.setFillColor(laneCol);
                    dash.setPosition(sf::Vector2f(rx + rw * 0.5f - 2.f, y));
                    window.draw(dash);
                }
            };

            // Roads drawn from the shared campus road list (keeps map + snapping in sync)
            for (const auto& rd : roads) {
                if (rd.isVertical)
                    drawVRoad(rd.x, rd.y, rd.width, rd.height);
                else
                    drawHRoad(rd.x, rd.y, rd.width, rd.height);
            }

            // 7. SIDEWALKS
            sf::RectangleShape sw(sf::Vector2f(WORLD_WIDTH, 16));
            sw.setFillColor(sf::Color(180, 160, 120));
            sw.setPosition(sf::Vector2f(0, 1395));
            window.draw(sw);
            sw.setPosition(sf::Vector2f(0, 1476));
            window.draw(sw);

            // 8. TREES
            for (const auto& tp : treePosns) drawTree(window, tp.x, tp.y);

            // 8b. DECORATIVE ELEMENTS
            // zebra crossing on the bottom main road
            drawZebraCrossing(window, 900, 1400, 80);

            for (const auto& lp : lampPosns) drawLamp(window, lp.x, lp.y, worldAnimTimer);
            for (const auto& bp : benchPosns) drawBench(window, bp.x, bp.y);
            for (const auto& fp : flowerPosns) drawFlowerBed(window, fp.x, fp.y, 60, 30);
            for (const auto& sp : signPosns) drawSignPost(window, sp.first.x, sp.first.y, sp.second, font);

            // 9. BUILDINGS
            for (const auto& b : buildings) {
                sf::RectangleShape body(sf::Vector2f(b.width, b.height));
                body.setFillColor(b.color);
                body.setOutlineThickness(2);
                body.setOutlineColor(sf::Color::Black);
                body.setPosition(sf::Vector2f(b.x, b.y));
                window.draw(body);

                sf::RectangleShape roof(sf::Vector2f(b.width + 10, 10));
                roof.setFillColor(b.roofColor);
                roof.setPosition(sf::Vector2f(b.x - 5, b.y - 10));
                window.draw(roof);

                if (b.hasChimney) {
                    sf::RectangleShape ch(sf::Vector2f(10, 20));
                    ch.setFillColor(sf::Color(100, 70, 40));
                    ch.setPosition(sf::Vector2f(b.x + b.width - 25, b.y - 26));
                    window.draw(ch);
                }

                int cols = max(1, (int)(b.width / 30));
                int rows = max(1, (int)(b.height / 35));
                for (int r = 0; r < rows; r++)
                    for (int c = 0; c < cols; c++) {
                        sf::RectangleShape win(sf::Vector2f(11, 14));
                        win.setFillColor(sf::Color(255, 255, 150));
                        win.setOutlineThickness(1);
                        win.setOutlineColor(sf::Color::Black);
                        win.setPosition(sf::Vector2f(b.x + 8 + c * 28, b.y + 14 + r * 33));
                        window.draw(win);
                    }

                sf::Text lbl(font, b.name, 16);
                lbl.setFillColor(sf::Color::White);
                lbl.setOutlineThickness(1.5f);
                lbl.setOutlineColor(sf::Color::Black);
                lbl.setPosition(sf::Vector2f(b.x + 3, b.y + b.height - 23));
                lbl.setStyle(sf::Text::Bold);
                window.draw(lbl);
            }

            // 10. SHAHEED MINAR DETAIL
            {
                sf::RectangleShape minar(sf::Vector2f(8, 80));
                minar.setFillColor(sf::Color(230, 230, 250));
                minar.setOutlineThickness(1);
                minar.setOutlineColor(sf::Color(100, 100, 150));
                minar.setPosition(sf::Vector2f(1413, 1090));
                window.draw(minar);
                sf::CircleShape cap(10);
                cap.setFillColor(sf::Color(200, 200, 240));
                cap.setPosition(sf::Vector2f(1403, 1085));
                window.draw(cap);
            }

            // 11. OBSTACLES
            if (special) Scenery::ground(window, *special, *player, worldAnimTimer);
            else for (const auto& obs : obstacles) {
                const bool pothole = obs.kind == CampusHazard::Kind::Pothole;
                sf::RectangleShape shape;
                if (pothole) {
                    shape.setSize(sf::Vector2f(32, 18));
                    shape.setFillColor(sf::Color(20, 20, 20));
                    shape.setOutlineThickness(1.5f);
                    shape.setOutlineColor(sf::Color(90, 90, 90));
                } else {
                    shape.setSize(sf::Vector2f(42, 15));
                    shape.setFillColor(sf::Color(255, 200, 0));
                    shape.setOutlineThickness(2.f);
                    shape.setOutlineColor(sf::Color::Black);
                }
                shape.setPosition(obs.at - sf::Vector2f(16, 8));
                window.draw(shape);

                if (!pothole) {
                    for (int i = 0; i < 3; i++) {
                        sf::RectangleShape stripe(sf::Vector2f(8, 15));
                        stripe.setFillColor(sf::Color::Black);
                        stripe.setPosition(obs.at + sf::Vector2f(-10 + i * 14, -8));
                        window.draw(stripe);
                    }
                    sf::Text bt(font, "BUMP", 8);
                    bt.setFillColor(sf::Color::Yellow);
                    bt.setOutlineColor(sf::Color::Black);
                    bt.setOutlineThickness(1);
                    bt.setPosition(obs.at - sf::Vector2f(14, 18));
                    window.draw(bt);
                }
            }

            // 11b. TIME OF DAY (U): tint the campus for afternoon / night.
            // Morning (the default) draws nothing, so the normal look is unchanged.
            // Drawn before passengers, markers and the rickshaw so they stay readable.
            // A special ride has its own weather.
            if (special) {
                Scenery::light(window, *special, *player, lampPosns);
            } else if (env.getCurrentTime() != 0) {
                sf::RectangleShape tod(camera.getSize());
                tod.setPosition(camera.getCenter() - camera.getSize() / 2.f);
                tod.setFillColor(env.getCurrentTime() == 1 ? sf::Color(255, 130, 30, 45)
                                                           : sf::Color(10, 15, 50, 150));
                window.draw(tod);
            }

            // 12. PASSENGER
            vector<Passenger*> people;
            if (special) people = special->people();
            else if (activePassenger) people = {activePassenger};
            for (Passenger* activePassenger : people) {
                if (waitingForNextMission || isGameOver || activePassenger->isPicked()) continue;
                activePassenger->draw(window);
                sf::Text pn(font, activePassenger->getPassengerName(), 11);
                pn.setFillColor(sf::Color::Cyan);
                pn.setOutlineColor(sf::Color::Black);
                pn.setOutlineThickness(1);
                pn.setPosition(sf::Vector2f(activePassenger->getX() - 20, activePassenger->getY() - 48));
                window.draw(pn);

                // Friendly pickup hint when the rickshaw is in range
                if (activePassenger->isNear()) {
                    sf::Text pickupHint(font, "PRESS SPACE TO PICK UP", 14);
                    pickupHint.setFillColor(sf::Color(80, 255, 120));
                    pickupHint.setOutlineColor(sf::Color::Black);
                    pickupHint.setOutlineThickness(2);
                    sf::FloatRect hb = pickupHint.getLocalBounds();
                    pickupHint.setOrigin(sf::Vector2f(hb.position.x + hb.size.x / 2.f, hb.position.y + hb.size.y / 2.f));
                    pickupHint.setPosition(sf::Vector2f(activePassenger->getX(), activePassenger->getY() - 66.f));
                    window.draw(pickupHint);
                }
            }

            // 13. DESTINATION MARKER
            const bool dropping = special ? special->isDropping() && special->ride != SpecialRide::Vip
                                          : activeMission && activeMission->isPassengerPicked();
            if (dropping && !waitingForNextMission && !isGameOver && activeMission->getStatus() == 1) {
                float destX = activeMission->getTargetX();
                float destY = activeMission->getTargetY();

                static float pulse = 0;
                pulse += 0.1f;
                float radius = 20.0f + sin(pulse) * 5.0f;

                sf::CircleShape greenSignal(radius);
                greenSignal.setFillColor(sf::Color(0, 255, 0, 100));
                greenSignal.setOutlineThickness(3);
                greenSignal.setOutlineColor(sf::Color::Green);
                greenSignal.setOrigin(sf::Vector2f(radius, radius));
                greenSignal.setPosition(sf::Vector2f(destX, destY));
                window.draw(greenSignal);

                sf::Text dropText(font, "DROP HERE", 10);
                dropText.setFillColor(sf::Color::Green);
                dropText.setOutlineThickness(1);
                dropText.setOutlineColor(sf::Color::Black);
                dropText.setPosition(sf::Vector2f(destX - 25, destY - 30));
                if (!special) window.draw(dropText);      // the ride panel names the place

                float ddx = player->getX() - destX;
                float ddy = player->getY() - destY;
                float dist = sqrt(ddx*ddx + ddy*ddy);
                sf::Text dt_(font, to_string((int)dist) + " m", 13);
                dt_.setFillColor(sf::Color::Yellow);
                dt_.setOutlineColor(sf::Color::Black);
                dt_.setOutlineThickness(1);
                dt_.setPosition(sf::Vector2f(destX + 26, destY - 12));
                if (!special) window.draw(dt_);
            }

            // 14. PLAYER
            player->setPassengerAboard(special ? special->isDropping() : activeMission && activeMission->isPassengerPicked());
            player->setTimeOfDay(env.getCurrentTime());
            auto* race = dynamic_cast<RaceRide*>(special.get());
            // The rickshaw further down is the one in front
            const bool rivalInFront = race && race->rival().getY() > player->getY();
            if (race && !rivalInFront) race->rival().draw(window);
            player->draw(window);
            if (rivalInFront) race->rival().draw(window);
            if (special) Scenery::air(window, *special, *player, worldAnimTimer);

            // 15. MINIMAP
            minimap.draw(window, player->getX(), player->getY(), 0);

            // 16. HUD and the panels over the game
#ifdef __EMSCRIPTEN__   // the page scales missions down on small screens, and has its own pause button
            const float hudZoom = static_cast<float>(web_hud_zoom());
            const bool pauseButton = false;
#else
            const bool pauseButton = true;
#endif
            const bool ended = isGameOver || waitingForNextMission;
            resultTime = ended ? resultTime + dt : 0.f;
            if (briefing) {
                Hud::briefing(window, *playingScreen, special->ride, AuthManager::getCurrentUser().getStars(special->ride), hudZoom, worldAnimTimer);
            } else if (ended && special) {
                Hud::SpecialResult result;
                result.done = waitingForNextMission;
                result.ride = special->ride;
                result.reason = failReason(special->getDialogue());
                result.fare = special->getFareReward();
                result.stars = special->stars();
                result.seconds = special->getTimeLimit() - special->getTimeLeft();
                result.record = newRecord;
                Hud::result(window, *playingScreen, result, hudZoom, resultTime);
            } else if (ended) {
                Hud::RideResult result;
                result.done = waitingForNextMission;
                result.custom = isCustomMission;
                result.score = totalScore;
                result.finished = std::max(0, currentMissionIdx);
                result.canRetry = canRetry();
                result.opensSpecials = result.done && !isCustomMission && isLastMission();
                if (activeMission) {
                    result.reason = failReason(activeMission->getDialogue());
                    result.fare = activeMission->getFareReward();
                    result.seconds = activeMission->getTimeLimit() - activeMission->getTimeLeft();
                }
                if (!isCustomMission && currentMissionIdx + 1 < (int)missions.size()) {
                    const auto& next = *missions[currentMissionIdx + 1];
                    result.next = shortName(next.getPassengerName()) + " to " + next.getDestinationName();
                }
                Hud::result(window, *playingScreen, result, hudZoom, resultTime);
            } else if (helpOpen) {
                Hud::help(window, *playingScreen, hudZoom);
            } else if (paused) {
                Hud::paused(window, *playingScreen, hudZoom);
            } else if (activeMission) {
                Hud::RideStatus status;
                status.heading = isCustomMission ? "Custom ride" : "Mission " + to_string(currentMissionIdx + 1) + " of 5";
                status.passenger = isCustomMission ? "your passenger" : shortName(activeMission->getPassengerName());
                status.noFuel = player->getFuel() <= 0.f;
                status.waiting = !activeMission->isPassengerPicked();
                status.destination = isCustomMission ? "the drop point" : activeMission->getDestinationName();
                status.aboard = activeMission->isPassengerPicked();
                status.score = totalScore;
                status.fare = activeMission->getFareReward();
                status.fuel = player->getFuelPercent() / 100.f;
                status.body = player->getHealth() / 100.f;
                status.timeLeft = activeMission->getTimeLeft();
                status.timeLimit = activeMission->getTimeLimit();
                for (const auto& rule : activeMission->getRequirements()) {
                    const bool broken = activeMission->isBroken(rule);
                    if (rule.type == RequirementType::NO_DAMAGE) status.rules.push_back({Art::Icon::Shield, "No damage", broken});
                    if (rule.type == RequirementType::NO_BOOST) status.rules.push_back({Art::Icon::Speed, "No boost", broken});
                    if (rule.type == RequirementType::FUEL_LIMIT)
                        status.rules.push_back({Art::Icon::Drop, "Fuel " + to_string((int)rule.value) + "%+", broken});
                }
                // First the passenger, then the destination
                const bool toPassenger = activePassenger && !status.aboard;
                const sf::Vector2f stop = toPassenger ? sf::Vector2f(activePassenger->getX(), activePassenger->getY())
                                                      : sf::Vector2f(activeMission->getTargetX(), activeMission->getTargetY());
                status.distance = (stop - sf::Vector2f(player->getX(), player->getY())).length();
                auto onScreen = [&](sf::Vector2f place) {
                    return (place - camera.getCenter()).componentWiseMul(window.getDefaultView().getSize().componentWiseDiv(camera.getSize()))
                         + window.getDefaultView().getSize() / 2.f;
                };
                status.stop = onScreen(stop);
                if (special) {
                    status.heading = specialInfo(special->ride).name;
                    status.corner = "Up to " + to_string(specialInfo(special->ride).fare) + " TK";
                    status.aboard = special->isDropping();
                    status.running = special->isPassengerPicked() && !special->isHeld();
                    status.task = special->task();
                    status.hasStop = special->hasStop();
                    status.stopWords = special->stopWords();
                    status.meter = special->meter();
                    status.words = special->words();
                    status.speaker = onScreen(special->speaker());
                    status.banner = special->banner();
                    if (special->ride == SpecialRide::Tea && special->isPassengerPicked())
                        status.glass = static_cast<TeaRide&>(*special).swing();
                }
                Hud::ride(window, *playingScreen, status, hudZoom, worldAnimTimer, pauseButton);
            }
        } 
        else {
            window.setView(screenView());

            // ui draw hbe
            currentState->render(window);
        }

        // Stop engine/wind when not actively driving a mission
        if (!isPlaying || paused || isGameOver || waitingForNextMission) {
            SoundManager::stopEngine();
            SoundManager::stopWind();
        }

        // Fade in after a change of screen
        if (fadeLeft > 0.f) {
            window.setView(window.getDefaultView());
            sf::RectangleShape veil(window.getDefaultView().getSize());
            veil.setFillColor(sf::Color(7, 26, 41, static_cast<std::uint8_t>(220.f * fadeLeft / FADE_TIME)));
            window.draw(veil);
            fadeLeft -= dt;
        }

        // Pointer: a hand over anything that can be clicked
        const bool wantHand = currentState->mouseOnButton();
        if (wantHand != handShown && arrowCursor && handCursor) {
            window.setMouseCursor(wantHand ? *handCursor : *arrowCursor);
            handShown = wantHand;
        }

        window.display();
    }  

    // Cleanup
    cout << "\n========== GAME SHUTDOWN ==========\n";
    cout << "Final Score: " << totalScore << "\n";
    cout << "Cleaning up resources...\n";
    
    delete player;
    delete currentState;
    for (auto m : missions) delete m;
    for (auto p : passengers) delete p;
    delete customPassenger;
    delete customMission;
    
    cout << "[OK] Cleanup complete. Goodbye!\n";
    return 0;
}  