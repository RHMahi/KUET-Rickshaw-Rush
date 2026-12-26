#include "../include/SpecialMissions.h"
#include <algorithm>
#include <cmath>

namespace KUET {

    using Point = sf::Vector2f;
    using Kind = CampusHazard::Kind;
    using Art::Icon;

    namespace {
        constexpr float West = 3.14159265f, North = -1.5707963f, East = 0.f;
        constexpr float StopRadius = 70.f;

        // A speed breaker over the full width of a road
        CampusHazard breakerAcross(Point at, bool vertical) {
            return {Kind::Breaker, at, 5, vertical ? Point(62.f, 16.f) : Point(16.f, 62.f)};
        }
        CampusHazard pothole(float x, float y) { return {Kind::Pothole, {x, y}, 15, {24.f, 16.f}}; }
        CampusHazard puddle(float x, float y) { return {Kind::Puddle, {x, y}, 0}; }

        int percent(float share) { return (int)std::lround(share * 100.f); }
        std::string taka(int amount) { return std::to_string(amount) + " TK"; }
    }

    const SpecialInfo& specialInfo(SpecialRide ride) {
        static const SpecialInfo all[SpecialRideCount] = {
            {"5 Minutes to the Exam", "Tuhin overslept, and the gate is closing",
             {{{Icon::Clock, "The gate of the exam hall closes with the clock"},
               {Icon::Person, "Listen to Tuhin: something may be missing"},
               {Icon::Speed, "Boost is allowed, but it empties the tank"}}},
             "3 stars: arrive while the gate is still a third open", 150, 34},
            {"While the Tea Is Hot", "A full glass for Professor Karim",
             {{{Icon::Tea, "Tea spills when you start, turn or brake hard"},
               {Icon::Shield, "Cross speed breakers slowly, avoid potholes"},
               {Icon::Coin, "Every drop left in the glass raises the tip"}}},
             "3 stars: bring at least 85% of the tea", 160, 45},
            {"Rainy Day", "Wet roads, double fare",
             {{{Icon::Drop, "Wet roads are slippery: brake early"},
               {Icon::Speed, "Puddles that bubble hide a pothole"},
               {Icon::Shield, "The third pothole soaks Shila's notes"}}},
             "3 stars: don't hit a single pothole", 200, 45},
            {"Mama vs Mama", "Beat Kuddus Mama to the passengers",
             {{{Icon::Person, "Whoever reaches a passenger first gets the fare"},
               {Icon::Cup, "The first to 3 passengers wins"},
               {Icon::Speed, "Save your boost for the close ones"}}},
             "3 stars: win 3 to 0", 240, 150},
            {"Night at the Halls", "Three students, three halls, no light",
             {{{Icon::Bolt, "Potholes only show in your headlight"},
               {Icon::Pin, "Stop at each hall before its gate is locked"},
               {Icon::Shield, "Every bump costs 15 TK"}}},
             "3 stars: no bumps, with time to spare", 210, 50},
            {"Convocation VIP", "Show the chief guest around, without a jolt",
             {{{Icon::Camera, "Stand still at each sight for the photo"},
               {Icon::Shield, "One pothole or knock and the tour is over"},
               {Icon::Speed, "Cross speed breakers slowly"}}},
             "3 stars: finish with a third of the time left", 300, 75},
        };
        return all[(int)ride];
    }

    const CampusHazard* hazardUnder(const Rickshaw& rickshaw, const std::vector<CampusHazard>& hazards, float gentleSpeed) {
        // Only wheels that roll over it take the hit, not a parked rickshaw
        const float speed = rickshaw.getSpeed();
        const auto wheels = rickshaw.getWheels();
        for (const auto& hazard : hazards) {
            if (hazard.kind == Kind::Puddle || speed <= (hazard.kind == Kind::Breaker ? gentleSpeed : 30.f)) continue;
            for (Point wheel : wheels)
                if (hazard.area().contains(wheel)) return &hazard;
        }
        return nullptr;
    }

    // ===================== What all special rides share =====================

    SpecialMission::SpecialMission(SpecialRide which, const char* person, const char* place, Point from, Point to,
                                   Point start, float heading)
        : PassengerMission(person, place, to.x, to.y, specialInfo(which).fare), ride(which),
          waiting(from.x, from.y, person, place, specialInfo(which).fare), startAt(start), startHeading(heading) {
        initialTimeLimit = (float)specialInfo(which).seconds;
        addRequirement(RequirementType::TIME_ONLY, initialTimeLimit, "[Time: " + std::to_string((int)initialTimeLimit) + "s]");
    }

    void SpecialMission::Start(void* rickshaw) {
        PassengerMission::Start(rickshaw);
        playerRef->placeAt(startAt.x, startAt.y, startHeading);
        waiting.reset();
        aboard = false;
        starCount = 0;
        fareReward = specialInfo(ride).fare;
        clock = speechLeft = headlineLeft = 0.f;
        speech.clear();
        headline.clear();
        cues.clear();
        reset();
    }

    void SpecialMission::Update(float dt, void* rickshaw) {
        playerRef = static_cast<Rickshaw*>(rickshaw);
        const bool running = missionStatus == 1 && !missionCompleted;
        if (running) IMission::Update(dt, rickshaw);
        if (!running) return;
        if (missionStatus == 3) return fail(tooLate());

        clock += dt;
        if ((speechLeft -= dt) <= 0.f) speech.clear();
        if ((headlineLeft -= dt) <= 0.f) headline.clear();
        if (!passengerPicked) return;
        if (!aboard) {
            aboard = true;
            board();
        }
        drive(dt, *playerRef);
    }

    void SpecialMission::bumped(const CampusHazard& hazard) {
        if (passengerPicked && missionStatus == 1 && !missionCompleted) onBump(hazard);
    }
    void SpecialMission::knocked() {
        if (passengerPicked && missionStatus == 1 && !missionCompleted) onKnock();
    }

    std::string SpecialMission::task() const {
        return passengerPicked ? "Take them to " + destinationName : "Pick up " + passengerName;
    }

    sf::Vector2f SpecialMission::speaker() const {
        return passengerPicked ? Point(playerRef->getX(), playerRef->getY()) : Point(waiting.getX(), waiting.getY());
    }

    std::vector<SpecialMission::Cue> SpecialMission::takeCues() {
        std::vector<Cue> taken;
        taken.swap(cues);
        return taken;
    }

    void SpecialMission::say(const std::string& line, float seconds) {
        speech = line;
        speechLeft = seconds;
    }
    void SpecialMission::announce(const std::string& line, float seconds) {
        headline = line;
        headlineLeft = seconds;
    }
    void SpecialMission::goTo(const RideStop& stop) {
        destinationName = stop.name;
        targetX = stop.at.x;
        targetY = stop.at.y;
    }

    void SpecialMission::finish(int fare, int stars) {
        fareReward = fare;
        starCount = std::clamp(stars, 1, 3);
        passengerDropped = missionCompleted = true;
        speech.clear();
        headline.clear();
        dialogue = "MISSION COMPLETE! +" + taka(fare) + "!";
    }
    void SpecialMission::fail(const std::string& reason) {
        missionStatus = 3;
        speech.clear();
        headline.clear();
        dialogue = "Failed: " + reason + " Mission Failed!";
    }

    float SpecialMission::distanceTo(Point place) const {
        return (Point(playerRef->getX(), playerRef->getY()) - place).length();
    }
    bool SpecialMission::isStoppedAt(Point place) const {
        return distanceTo(place) < StopRadius && playerRef->getSpeed() < 35.f;
    }

    // ===================== 1. Exam =====================

    ExamRide::ExamRide()
        : SpecialMission(SpecialRide::Exam, "Tuhin", "the exam hall", {592.f, 1262.f}, {1005.f, 1264.f}, {760.f, 1267.f}, West),
          rafi(1240.f, 290.f, "Rafi", "", 0) {
        rafi.dress(sf::Color(34, 166, 92), sf::Color(50, 50, 70));
        extras = {pothole(1072.f, 560.f), pothole(1108.f, 760.f), pothole(900.f, 1281.f), pothole(429.f, 869.f), breakerAcross({417.f, 1000.f}, true)};
    }
    sf::Vector2f ExamRide::gate() const { return {1005.f, 1236.f}; }
    sf::Vector2f ExamRide::friendAt() const { return {1197.f, 306.f}; }
    float ExamRide::gateOpen() const { return std::clamp(timeShare(), 0.f, 1.f); }

    void ExamRide::reset() {
        stage = Stage::ToHall;
        riding = 0.f;
        rafi.pickUp();                          // not there until he is needed
        goTo({"the exam hall", {1005.f, 1264.f}});
        say("Mama! Over here! My exam starts in 5 minutes!", 4.f);
    }
    void ExamRide::board() { say("The exam hall, mama! Before the gate shuts!"); }

    void ExamRide::drive(float dt, Rickshaw&) {
        riding += dt;
        const RideStop hall{"the exam hall", {1005.f, 1264.f}};
        switch (stage) {
            case Stage::ToHall:
                // He remembers on the way, and at the latest when the gate is in sight
                if (riding > 1.7f || distanceTo(hall.at) < 210.f) {
                    stage = Stage::ToFriend;
                    goTo({"Rafi at the library", friendAt()});
                    rafi.reset();
                    say("Oh no, my ADMIT CARD! Rafi has it, at the library!", 5.f);
                    announce("Admit card!", 1.8f);
                    cue(Cue::Bad);
                }
                break;
            case Stage::ToFriend:
                if (distanceTo(friendAt()) < StopRadius + 10.f) {
                    stage = Stage::Back;
                    rafi.pickUp();
                    goTo(hall);
                    say("Got it! Thanks, Rafi! Now fly, mama!", 4.f);
                    cue(Cue::Good);
                }
                break;
            case Stage::Back:
                if (distanceTo(hall.at) < StopRadius) {
                    const float open = gateOpen();
                    finish(100 + (int)std::lround(50.f * std::min(1.f, open * 3.f)), open >= 0.33f ? 3 : open >= 0.15f ? 2 : 1);
                } else if (timeShare() < 0.25f && words().empty() && distanceTo(hall.at) < 500.f) {
                    say("Hold the gate! We're coming!", 2.5f);
                }
                break;
        }
    }

    RideMeter ExamRide::meter() const { return {Icon::Lock, "Gate", percent(gateOpen()) > 0 ? "open " + std::to_string(percent(gateOpen())) + "%" : "shut", gateOpen()}; }
    std::string ExamRide::task() const {
        if (!passengerPicked) return "Pick up Tuhin";
        return stage == Stage::ToFriend ? "Get the admit card from Rafi" : "Reach the exam hall";
    }

    // ===================== 2. Tea =====================

    TeaRide::TeaRide()
        : SpecialMission(SpecialRide::Tea, "Chhotu", "the Institute Building", {1430.f, 1404.f}, {300.f, 420.f}, {1600.f, 1440.f}, West) {
        extras = {breakerAcross({1410.f, 1010.f}, true), pothole(1392.f, 660.f), breakerAcross({1220.f, 855.f}, false),
                  pothole(1108.f, 600.f), breakerAcross({1220.f, 315.f}, false), breakerAcross({417.f, 1150.f}, true),
                  pothole(700.f, 421.f)};
    }
    sf::Vector2f TeaRide::stall() const { return {1430.f, 1374.f}; }

    void TeaRide::reset() {
        level = 1.f;
        slosh = sloshSpeed = {};
        warned = 0;
        say("Mama! Hot tea for Professor Karim, quick!", 4.f);
    }
    void TeaRide::board() {
        lastVelocity = playerRef->getVelocity();
        say("Full to the brim. Easy on the turns!");
    }

    void TeaRide::spill(float share) {
        level = std::max(0.f, level - share);
        if (level < 0.2f) return fail("Most of the tea is on the seat!");
        // One remark each time another quarter of the glass is gone
        const int lost = (int)((1.f - level) / 0.25f);
        if (lost > warned) {
            warned = lost;
            say(lost == 1 ? "The tea! Slowly, mama!" : lost == 2 ? "Half of it is gone!" : "There's hardly any left!", 2.4f);
        }
    }

    void TeaRide::drive(float dt, Rickshaw& rickshaw) {
        // The tea lags behind the glass like a weight on a spring
        constexpr float stiffness = 60.f, damping = 5.f, push = 0.16f, rim = 1.f;
        const Point velocity = rickshaw.getVelocity(), change = velocity - lastVelocity;
        lastVelocity = velocity;
        const int steps = std::max(1, (int)std::ceil(dt * 120.f));
        const float h = dt / steps;
        for (int i = 0; i < steps; ++i) {
            sloshSpeed -= change * (push / steps);
            sloshSpeed -= (slosh * stiffness + sloshSpeed * damping) * h;
            slosh += sloshSpeed * h;
            const float over = slosh.length() - rim;
            if (over > 0.f) spill(over * 0.45f * h);
            if (missionStatus == 3) return;
        }
        if (isStoppedAt({targetX, targetY}))
            finish(60 + (int)std::lround(100.f * level), level >= 0.85f ? 3 : level >= 0.6f ? 2 : 1);
    }

    void TeaRide::onBump(const CampusHazard& hazard) {
        cue(Cue::Bad);
        spill(hazard.kind == Kind::Pothole ? 0.18f : 0.11f);
    }
    void TeaRide::onKnock() { spill(0.12f); }

    RideMeter TeaRide::meter() const { return {Icon::Tea, "Tea", std::to_string(percent(level)) + "%", level}; }
    std::string TeaRide::task() const { return passengerPicked ? "Bring the tea to the Institute" : "Pick up Chhotu and the tea"; }

    // ===================== 3. Rain =====================

    RainRide::RainRide()
        : SpecialMission(SpecialRide::Rain, "Shila", "Staff Tower", {1770.f, 1392.f}, {417.f, 240.f}, {1835.f, 1290.f}, -North) {
        extras = {pothole(1500.f, 1408.f), pothole(1270.f, 1450.f), pothole(1030.f, 1408.f), pothole(610.f, 1450.f),
                  pothole(399.f, 1170.f), pothole(435.f, 960.f), pothole(399.f, 520.f), pothole(430.f, 329.f),
                  pothole(1392.f, 1010.f), pothole(1428.f, 620.f), pothole(1180.f, 869.f), pothole(860.f, 841.f),
                  pothole(1072.f, 700.f), pothole(820.f, 421.f), pothole(590.f, 393.f), pothole(900.f, 1281.f)};
        for (const auto& [x, y] : {std::pair(1590.f, 1452.f), {1390.f, 1430.f}, {1150.f, 1445.f}, {920.f, 1452.f}, {800.f, 1430.f},
                                   {430.f, 1330.f}, {404.f, 1060.f}, {428.f, 820.f}, {410.f, 610.f}, {426.f, 440.f},
                                   {1410.f, 1060.f}, {1396.f, 760.f}, {1412.f, 480.f}, {1290.f, 850.f}, {1000.f, 866.f}, {740.f, 850.f},
                                   {1100.f, 560.f}, {960.f, 400.f}, {700.f, 412.f}, {1300.f, 312.f}, {1822.f, 1100.f}, {650.f, 1262.f}})
            extras.push_back(puddle(x, y));
    }

    void RainRide::reset() {
        hits = 0;
        flash = 0.f;
        nextFlash = 3.f;
        say("Mama! I'll pay double, just keep my notes dry!", 4.f);
    }
    void RainRide::board() { say("Careful, the road is slippery!"); }

    void RainRide::drive(float dt, Rickshaw&) {
        flash = std::max(0.f, flash - dt * 1.8f);
        if ((nextFlash -= dt) <= 0.f) {
            flash = 1.f;
            nextFlash = 7.f + 3.f * std::sin(time() * 2.3f);
            cue(Cue::Thunder);
        }
        if (isStoppedAt({targetX, targetY})) finish(200 - 30 * hits, 3 - hits);
    }

    void RainRide::onBump(const CampusHazard& hazard) {
        if (hazard.kind != Kind::Pothole) return;
        cue(Cue::Bad);
        if (++hits >= HitsAllowed) return fail("Shila's notes are soaked!");
        say(hits == 1 ? "My notes! That was a pothole!" : "One more splash and they're ruined!", 2.6f);
    }

    RideMeter RainRide::meter() const {
        const int dry = HitsAllowed - hits;
        return {Icon::Drop, "Dry notes", std::to_string(dry) + " of " + std::to_string(HitsAllowed), (float)dry / HitsAllowed};
    }
    std::string RainRide::task() const { return passengerPicked ? "Stop at Staff Tower" : "Pick up Shila"; }

    // ===================== 4. Mama vs Mama =====================

    RaceRide::RaceRide(int playerPaint)
        : SpecialMission(SpecialRide::Race, "the first passenger", "", {0.f, 0.f}, {0.f, 0.f}, {1000.f, 1440.f}, West),
          other(1000.f, 1400.f), walls(buildCampusWalls()) {
        other.applyPaint(playerPaint == 2 ? 1 : 2);       // never the same colour as the player
        other.setRoads(buildCampusRoads());
    }

    void RaceRide::reset() {
        callers = {{"Mitu", {1197.f, 300.f}}, {"Sajib", {900.f, 842.f}}, {"Nila", {1424.f, 1180.f}}, {"Hasan", {1822.f, 1000.f}},
                   {"Tania", {1424.f, 480.f}}, {"Rubel", {737.f, 1254.f}}, {"Jui", {404.f, 780.f}}, {"Apu", {1300.f, 70.f}},
                   {"Farhan", {560.f, 394.f}}, {"Rima", {1400.f, 1415.f}}};
        mine = theirs = 0;
        caller = -1;
        countdown = 3.6f;
        nextCall = 0.f;
        sinceBump = 5.f;
        stuck = 0.f;
        pilot.stop();
        other.placeAt(1000.f, 1400.f);
        other.setSpeedMult(1.f + (playerRef->getSpeedMult() - 1.f) * 0.7f - 0.06f);     // Kuddus has a garage, too
        waiting.pickUp();                       // nobody is calling yet
        passengerPicked = true;                 // no pickup before the clock starts
        say("Kuddus: These passengers are mine, mama!", 3.4f);
    }

    // Someone about as far from one rickshaw as from the other, and not next door
    void RaceRide::call(const Rickshaw& rickshaw) {
        const auto& paths = CampusPaths::get();
        const auto fromPlayer = paths.from({rickshaw.getX(), rickshaw.getY()}), fromRival = paths.from({other.getX(), other.getY()});
        float best = 1e9f;
        for (int i = 0; i < (int)callers.size(); ++i) {
            if (callers[i].done) continue;
            const float player = fromPlayer.at(callers[i].at), rival = fromRival.at(callers[i].at);
            const float unfair = std::fabs(player - rival) + std::max(0.f, 650.f - std::min(player, rival)) * 2.f;
            if (unfair < best) {
                best = unfair;
                caller = i;
            }
        }
        callers[caller].done = true;
        const RideStop& who = callers[caller];
        goTo(who);
        passengerName = who.name;
        waiting = Passenger(who.at.x, who.at.y, who.name, "", specialInfo(ride).fare / Goal);
        say(who.name + ": Eije mama! Over here!", 2.4f);
        pilot.follow(paths.way({other.getX(), other.getY()}, who.at));
        cue(Cue::Bell);
    }

    void RaceRide::taken(bool byPlayer) {
        (byPlayer ? mine : theirs)++;
        waiting.pickUp();
        pilot.stop();
        caller = -1;
        nextCall = 1.3f;
        cue(byPlayer ? Cue::Good : Cue::Bad);
        if (mine == Goal) return finish(specialInfo(ride).fare - 30 * theirs, 3 - theirs);
        if (theirs == Goal) return fail("Kuddus Mama got 3 passengers first!");
        announce(byPlayer ? "You got it!" : "Kuddus got it!", 1.2f);
        if (!byPlayer) say("Kuddus: Too slow, mama!", 2.2f);
    }

    void RaceRide::drive(float dt, Rickshaw& rickshaw) {
        if (countdown > 0.f) {
            countdown -= dt;
            if (countdown <= 0.f) {
                announce("Go!", 0.9f);
                startTimer();
            } else if (countdown < 3.f) announce(std::to_string((int)std::ceil(countdown)), 0.2f);
            return;
        }
        if (caller < 0 && (nextCall -= dt) <= 0.f) call(rickshaw);

        // Kuddus boosts when he is about to lose
        const bool hurry = mine > theirs && mine == Goal - 1;
        other.refillFuel();
        other.drive(dt, pilot.steer({other.getX(), other.getY()}), hurry && std::fmod(time(), 4.f) < 1.4f);
        for (const auto& wall : walls) other.pushOutOf(wall);
        // Held up by a corner or a rickshaw: look for the way again
        stuck = caller >= 0 && other.getSpeed() < 30.f ? stuck + dt : 0.f;
        if (stuck > 1.f) {
            stuck = 0.f;
            pilot.follow(CampusPaths::get().way({other.getX(), other.getY()}, callers[caller].at));
        }
        static const std::vector<CampusHazard> bumps = buildCampusHazards();
        if ((sinceBump += dt) > 1.f && hazardUnder(other, bumps, 30.f)) {
            other.hitBump();
            sinceBump = 0.f;
        }

        // Two rickshaws side by side push each other away
        const Point gap = Point(rickshaw.getX(), rickshaw.getY()) - Point(other.getX(), other.getY());
        constexpr float room = 52.f;
        if (gap.length() < room) {
            const Point way = gap.length() > 0.5f ? gap.normalized() : Point(0.f, 1.f);
            const float push = std::min((room - gap.length()) * 0.5f, 220.f * dt);
            rickshaw.nudge(way * push);
            other.nudge(way * -push);
        }

        if (caller < 0) return;
        const Point at = callers[caller].at;
        const float player = distanceTo(at), rival = (Point(other.getX(), other.getY()) - at).length();
        if (std::min(player, rival) < 60.f) taken(player <= rival);
    }

    sf::Vector2f RaceRide::speaker() const {
        const bool rivalTalks = words().rfind("Kuddus", 0) == 0;
        return rivalTalks ? Point(other.getX(), other.getY()) : Point(waiting.getX(), waiting.getY());
    }

    RideMeter RaceRide::meter() const {
        return {Icon::Cup, "You " + std::to_string(mine), std::to_string(theirs) + " Kuddus", mine + theirs ? (float)mine / (mine + theirs) : 0.5f};
    }
    std::string RaceRide::task() const {
        return countdown > 0.f ? "Get ready!" : caller < 0 ? "Who calls next?" : "Reach " + passengerName + " before Kuddus";
    }

    // ===================== 5. Night =====================

    NightRide::NightRide()
        : SpecialMission(SpecialRide::Night, "Mim and her friends", "Rokeya Hall", {1197.f, 300.f}, {1385.f, 465.f}, {1090.f, 420.f}, North) {
        waiting.dress(sf::Color(236, 54, 128), sf::Color(90, 30, 90));
        others = {Passenger(1171.f, 304.f, "Sakib", "", 0), Passenger(1223.f, 303.f, "Nayeem", "", 0)};
        others[0].dress(sf::Color(34, 166, 92), sf::Color(40, 44, 60));
        others[1].dress(sf::Color(66, 150, 220), sf::Color(70, 56, 40));
        extras = {pothole(1300.f, 301.f), pothole(1392.f, 640.f), pothole(1428.f, 930.f), pothole(1200.f, 841.f), pothole(1108.f, 560.f),
                  pothole(1072.f, 800.f), pothole(880.f, 1281.f), pothole(560.f, 1281.f), pothole(435.f, 1080.f), pothole(399.f, 930.f),
                  pothole(860.f, 421.f), pothole(640.f, 393.f), pothole(435.f, 480.f)};
    }

    void NightRide::reset() {
        stops = {{"Rokeya Hall", {1398.f, 465.f}}, {"Amar Ekushey Hall", {737.f, 1267.f}}, {"Male Hall 1", {400.f, 780.f}}};
        bumps = 0;
        riding = 0.f;
        for (auto& person : others) person.reset();
        goTo(stops[0]);
        say("Three of us, mama! The halls lock up at 10!", 4.f);
    }
    void NightRide::board() {
        for (auto& person : others) person.pickUp();
        say("Squeeze in, everyone! Go, mama!");
        nearest();
    }
    int NightRide::left() const { return (int)std::count_if(stops.begin(), stops.end(), [](const RideStop& s) { return !s.done; }); }

    // The arrow shows the closest hall that is left; any order will do
    void NightRide::nearest() {
        const RideStop* best = nullptr;
        for (const auto& stop : stops)
            if (!stop.done && (!best || distanceTo(stop.at) < distanceTo(best->at))) best = &stop;
        if (best) goTo(*best);
    }

    void NightRide::drive(float dt, Rickshaw& rickshaw) {
        const float before = riding;
        riding += dt;
        if (before < 6.f && riding >= 6.f) {
            announce("Load shedding!", 2.2f);
            say("There goes the electricity. Good luck, mama!", 3.2f);
            cue(Cue::Bad);
        }
        if (before < 21.f && riding >= 21.f) say("The lamps are back!", 2.f);

        nearest();
        for (auto& stop : stops) {
            if (stop.done || !isStoppedAt(stop.at)) continue;
            stop.done = true;
            rickshaw.refillFuel();
            if (!left()) return finish(specialInfo(ride).fare - 15 * std::min(bumps, 8), bumps == 0 && timeShare() >= 0.15f ? 3 : bumps <= 2 ? 2 : 1);
            cue(Cue::Good);
            say(left() == 1 ? "Thanks, mama! One more to go." : "Thanks, mama! Two more to go.", 2.4f);
            nearest();
        }
    }

    void NightRide::onBump(const CampusHazard&) {
        ++bumps;
        cue(Cue::Bad);
        say(bumps == 1 ? "Ouch! Couldn't you see that one?" : "Mama, my head!", 2.2f);
    }

    float NightRide::lamps() const {
        if (riding < 6.f) return 1.f;
        if (riding < 6.7f) return std::fmod(riding * 9.f, 1.f) < 0.5f ? 0.8f : 0.1f;      // flickers, then goes out
        if (riding < 21.f) return 0.f;
        return riding < 21.5f ? (std::fmod(riding * 9.f, 1.f) < 0.5f ? 0.9f : 0.2f) : 1.f;
    }

    RideMeter NightRide::meter() const {
        const int done = (int)stops.size() - left();
        return {Icon::Person, "Home", std::to_string(done) + " of " + std::to_string(stops.size()), (float)done / stops.size()};
    }
    std::string NightRide::task() const { return passengerPicked ? "Stop at " + destinationName : "Pick up Mim and her friends"; }

    // ===================== 6. Convocation VIP =====================

    VipRide::VipRide()
        : SpecialMission(SpecialRide::Vip, "the chief guest", "KUET Library", {1808.f, 262.f}, {1197.f, 315.f}, {1835.f, 460.f}, North) {
        waiting.dress(sf::Color(28, 28, 38), sf::Color(28, 28, 38));
        extras = {breakerAcross({1300.f, 315.f}, false), pothole(1392.f, 560.f), breakerAcross({1410.f, 740.f}, true),
                  pothole(1428.f, 930.f), breakerAcross({1220.f, 855.f}, false), pothole(1108.f, 640.f)};
    }

    void VipRide::reset() {
        stops = {{"KUET Library", {1197.f, 315.f}}, {"Shaheed Minar", {1418.f, 1180.f}}, {"Auditorium", {1090.f, 912.f}}};
        hold = light = 0.f;
        goTo(stops[0]);
        say("Welcome to KUET! A gentle tour, please.", 4.f);
    }
    void VipRide::board() { say("My back is not what it was. No jolts, please!"); }

    void VipRide::drive(float dt, Rickshaw& rickshaw) {
        light = std::max(0.f, light - dt * 2.2f);
        const auto next = std::find_if(stops.begin(), stops.end(), [](const RideStop& s) { return !s.done; });
        if (next == stops.end()) {              // the last photo has just been taken
            if (light <= 0.f) finish(specialInfo(ride).fare, timeShare() >= 0.33f ? 3 : timeShare() >= 0.15f ? 2 : 1);
            return;
        }
        if (!isStoppedAt(next->at)) {
            hold = std::max(0.f, hold - 2.f * dt);
            return;
        }
        if (hold == 0.f) say("Smile! Hold still for the photo.", 2.f);
        hold += dt;
        if (hold < PoseTime) return;
        hold = 0.f;
        light = 1.f;
        next->done = true;
        rickshaw.refillFuel();
        cue(Cue::Photo);
        if (next + 1 != stops.end()) {
            goTo(*(next + 1));
            say(next == stops.begin() ? "Beautiful! Now the Shaheed Minar." : "Lovely. On to the Auditorium!", 2.8f);
        }
    }

    void VipRide::onBump(const CampusHazard& hazard) {
        fail(hazard.kind == Kind::Pothole ? "The chief guest felt that pothole!" : "Too fast over the speed breaker!");
    }
    void VipRide::onKnock() { fail("The chief guest felt that knock!"); }

    RideMeter VipRide::meter() const {
        const int done = (int)std::count_if(stops.begin(), stops.end(), [](const RideStop& s) { return s.done; });
        return {Icon::Camera, "Photos", std::to_string(done) + " of " + std::to_string(stops.size()), std::max((float)done, 0.f) / stops.size()};
    }
    std::string VipRide::task() const {
        return !passengerPicked ? "Pick up the chief guest" : hold > 0.f ? "Hold still for the photo" : "Stop at " + destinationName;
    }

    std::unique_ptr<SpecialMission> makeSpecial(SpecialRide ride, int playerPaint) {
        switch (ride) {
            case SpecialRide::Exam:  return std::make_unique<ExamRide>();
            case SpecialRide::Tea:   return std::make_unique<TeaRide>();
            case SpecialRide::Rain:  return std::make_unique<RainRide>();
            case SpecialRide::Race:  return std::make_unique<RaceRide>(playerPaint);
            case SpecialRide::Night: return std::make_unique<NightRide>();
            case SpecialRide::Vip:   return std::make_unique<VipRide>();
        }
        return nullptr;
    }
}
