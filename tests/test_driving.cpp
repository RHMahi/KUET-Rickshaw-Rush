// How the rickshaw moves: building up speed, turning, rolling out, walls and roads
#include "doctest.h"
#include "../include/Missions.h"
#include <cmath>

using namespace KUET;

namespace {
    constexpr float kFrame = 1.f / 60.f;
    const sf::Vector2f kUp(0.f, -1.f), kDown(0.f, 1.f), kLeft(-1.f, 0.f), kRight(1.f, 0.f), kNone;

    void hold(Rickshaw& r, sf::Vector2f keys, float seconds, float frame = kFrame, bool boost = false) {
        const int frames = (int)std::lround(seconds / frame);
        for (int i = 0; i < frames; ++i) r.drive(frame, keys, boost);
    }
    float angleBetween(float a, float b) { return std::fabs(std::remainder(a - b, 2.f * 3.14159265f)); }

    Rickshaw onCampus(float x, float y) {
        Rickshaw r(x, y);
        r.setRoads(buildCampusRoads());
        return r;
    }
}

TEST_CASE("it builds up speed instead of jumping to it") {
    Rickshaw r(1000.f, 700.f);
    hold(r, kLeft, 0.1f);
    CHECK(r.getSpeed() > 5.f);
    CHECK(r.getSpeed() < 80.f);
    hold(r, kLeft, 2.f);
    CHECK(r.getSpeed() == doctest::Approx(200.f).epsilon(0.03));
    CHECK(r.getSpeedFraction() == doctest::Approx(1.f).epsilon(0.03));
}

TEST_CASE("it rolls to a stop after the keys are released") {
    Rickshaw r(1000.f, 700.f);
    hold(r, kLeft, 2.f);
    const float released = r.getX();
    hold(r, kNone, 0.1f);
    CHECK(r.getSpeed() > 100.f);
    hold(r, kNone, 1.9f);
    CHECK(r.getSpeed() == 0.f);
    CHECK(released - r.getX() > 30.f);
    CHECK(released - r.getX() < 130.f);
}

TEST_CASE("turning around is a U-turn, not a flip") {
    Rickshaw r(1000.f, 700.f);
    hold(r, kLeft, 1.5f);
    const float startY = r.getY();
    float before = r.getHeading(), widest = 0.f;
    for (int i = 0; i < 90; ++i) {
        r.drive(kFrame, kRight, false);
        CHECK(angleBetween(r.getHeading(), before) < 0.12f);
        before = r.getHeading();
        widest = std::max(widest, std::fabs(r.getY() - startY));
    }
    CHECK(r.getVelocity().x > 100.f);       // on its way back within 1.5 seconds
    CHECK(widest < 70.f);                   // about as wide as a road
    CHECK(angleBetween(r.getHeading(), 0.f) < 0.15f);
}

TEST_CASE("the ride is the same at any frame rate") {
    auto ride = [](float frame) {
        Rickshaw r = onCampus(1090.f, 500.f);
        hold(r, kDown, 1.5f, frame);
        hold(r, kLeft, 1.5f, frame);
        hold(r, kNone, 0.5f, frame);
        return sf::Vector2f(r.getX(), r.getY());
    };
    const sf::Vector2f normal = ride(1.f / 60.f);
    CHECK((ride(1.f / 30.f) - normal).length() < 8.f);
    CHECK((ride(1.f / 125.f) - normal).length() < 8.f);
}

TEST_CASE("along a road the driver eases to the middle of the lane") {
    Rickshaw r = onCampus(1700.f, 1470.f);  // bottom main road, middle at 1440
    hold(r, kLeft, 2.5f);
    CHECK(r.getY() == doctest::Approx(1440.f).epsilon(0.003));
    CHECK(angleBetween(r.getHeading(), 3.14159265f) < 0.05f);
}

TEST_CASE("it can leave the road, and open ground is slower") {
    Rickshaw r = onCampus(1835.f, 900.f);
    CHECK(r.isOnRoad());
    hold(r, kLeft, 1.6f);
    CHECK_FALSE(r.isOnRoad());
    CHECK(r.getSpeed() == doctest::Approx(130.f).epsilon(0.1));
}

TEST_CASE("boost is faster, burns more and is reported; Shift alone does nothing") {
    Rickshaw r(1500.f, 700.f);
    int reports = 0;
    r.setBoostCallback([&] { ++reports; });
    hold(r, kNone, 1.f, kFrame, true);
    CHECK(reports == 0);
    CHECK(r.getFuel() == doctest::Approx(100.f));
    hold(r, kLeft, 2.f, kFrame, true);
    CHECK(reports == 120);
    CHECK(r.isBoosting());
    CHECK(r.getSpeed() == doctest::Approx(300.f).epsilon(0.03));
    CHECK(r.getFuel() == doctest::Approx(93.f).epsilon(0.001));
}

TEST_CASE("a wall stops it, and it can turn away again") {
    Rickshaw r(1000.f, 700.f);
    const sf::FloatRect wall({700.f, 600.f}, {100.f, 200.f});
    auto push = [&](sf::Vector2f keys, float seconds) {
        for (int i = 0; i < (int)(seconds * 60.f); ++i) {
            r.drive(kFrame, keys, false);
            r.pushOutOf(wall);
            CHECK_FALSE(r.getBounds().findIntersection(sf::FloatRect({701.f, 601.f}, {98.f, 198.f})));
        }
    };
    push(kLeft, 2.f);
    CHECK(r.getSpeed() < 12.f);
    CHECK(r.getX() < 860.f);
    push(kRight, 1.6f);
    CHECK(r.getX() > 900.f);
}

TEST_CASE("a building corner doesn't hold it up") {
    // Down from the main gate and left: the corner of the Extension building is in the way
    Rickshaw r = onCampus(1805.f, 1370.f);
    const sf::FloatRect extension({1605.f, 1295.f}, {130.f, 100.f});
    for (int i = 0; i < 240; ++i) {
        r.drive(kFrame, i < 27 ? kDown : kLeft, false);
        r.pushOutOf(extension);
    }
    CHECK(r.getX() < 1520.f);
}

TEST_CASE("every road can be driven from end to end") {
    const auto walls = buildCampusWalls();
    for (const CampusRoad& road : buildCampusRoads()) {
        const sf::Vector2f from(std::max(90.f, road.isVertical ? road.x + road.width / 2.f : road.x + 45.f),
                                std::max(90.f, road.isVertical ? road.y + 45.f : road.y + road.height / 2.f));
        Rickshaw r = onCampus(from.x, std::min(from.y, 1435.f));
        const float length = std::min(road.isVertical ? road.height : road.width, road.isVertical ? 1330.f : 1800.f);
        float driven = 0.f;
        // Parked facing left at first, so leave time for the turn
        for (int i = 0; i < (int)(length / 200.f * 75.f) + 120 && driven <= length - 140.f; ++i) {
            r.drive(kFrame, road.isVertical ? kDown : kRight, false);
            for (const auto& wall : walls) r.pushOutOf(wall);
            driven = road.isVertical ? r.getY() - from.y : r.getX() - from.x;
        }
        INFO("road at ", road.x, ", ", road.y, ": ended at ", r.getX(), ", ", r.getY());
        CHECK(driven > length - 140.f);
    }
}

TEST_CASE("nothing on campus traps it") {
    const auto walls = buildCampusWalls();
    const sf::Vector2f ways[] = {kUp, kDown, kLeft, kRight, {1.f, 1.f}, {-1.f, 1.f}, {1.f, -1.f}, {-1.f, -1.f}};
    Rickshaw r = onCampus(1805.f, 1370.f);
    auto go = [&](sf::Vector2f keys, int frames) {
        for (int i = 0; i < frames; ++i) {
            r.drive(kFrame, keys, false);
            for (const auto& wall : walls) r.pushOutOf(wall);
        }
    };
    unsigned dice = 7;
    for (int turn = 0; turn < 400; ++turn) {
        dice = dice * 1103515245u + 12345u;
        go(ways[(dice >> 16) % 8], 30 + (int)((dice >> 20) % 90));
        if (turn % 8) continue;
        const Rickshaw here = r;
        float farthest = 0.f;
        for (sf::Vector2f way : ways) {
            r = here;
            go(way, 120);
            farthest = std::max(farthest, std::hypot(r.getX() - here.getX(), r.getY() - here.getY()));
        }
        r = here;
        INFO("at ", r.getX(), ", ", r.getY());
        CHECK(farthest > 80.f);
    }
}

TEST_CASE("a bump costs speed, not the ride") {
    Rickshaw r(1000.f, 700.f);
    hold(r, kLeft, 2.f);
    r.hitBump();
    CHECK(r.getSpeed() == doctest::Approx(120.f).epsilon(0.05));
    CHECK(r.getShake().length() > 0.f);
    hold(r, kLeft, 1.5f);
    CHECK(r.getSpeed() > 190.f);
    CHECK(r.getShake().length() == 0.f);
}

TEST_CASE("the fastest rickshaw stays on campus") {
    Rickshaw r = onCampus(1000.f, 700.f);
    r.setSpeedMult(1.45f);
    r.setTurbo(true);
    for (sf::Vector2f keys : {kLeft, kUp, kRight, kDown, sf::Vector2f(-1.f, 1.f)}) {
        hold(r, keys, 4.f, 0.1f, true);     // a slow computer, too
        CHECK(r.getX() >= 80.f);
        CHECK(r.getX() <= 1920.f);
        CHECK(r.getY() >= 80.f);
        CHECK(r.getY() <= 1440.f);
    }
}

TEST_CASE("every story mission can be driven in time without boost or turbo") {
    struct Leg { sf::Vector2f keys; float until; };   // hold the keys until x or y is reached
    struct Ride { PassengerMission* mission; sf::Vector2f start; std::vector<Leg> legs; };
    Mission1 m1; Mission2 m2; Mission3 m3; Mission4 m4; Mission5 m5;
    const Ride rides[] = {
        {&m1, {1805.f, 1370.f}, {{kUp, 895.f}, {kLeft, 1000.f}}},
        {&m2, { 960.f,  855.f}, {{kRight, 1050.f}, {kUp, 355.f}, {kRight, 1300.f}}},
        {&m3, {1130.f,  270.f}, {{kDown, 300.f}, {kRight, 1370.f}, {kDown, 1300.f}}},
        {&m4, {1410.f, 1170.f}, {{kDown, 1405.f}, {kLeft, 455.f}, {kUp, 1300.f}, {kRight, 800.f}}},
        {&m5, { 680.f, 1267.f}, {{kLeft, 455.f}, {kDown, 1405.f}, {kRight, 1900.f}}},
    };
    const auto walls = buildCampusWalls();
    for (const Ride& ride : rides) {
        Rickshaw r = onCampus(ride.start.x, ride.start.y);
        ride.mission->Start(&r);
        ride.mission->setPassengerPicked();
        float time = 0.f;
        for (const Leg& leg : ride.legs) {
            auto there = [&] {
                const float at = leg.keys.x != 0.f ? r.getX() : r.getY();
                return leg.keys.x + leg.keys.y > 0.f ? at >= leg.until : at <= leg.until;
            };
            while (!there() && !ride.mission->isMissionCompletedFlag() && ride.mission->getStatus() == 1) {
                r.drive(kFrame, leg.keys, false);
                for (const auto& wall : walls) r.pushOutOf(wall);
                ride.mission->Update(kFrame, &r);
                time += kFrame;
            }
        }
        INFO(ride.mission->getPassengerName(), " took ", time, " s, ended at ", r.getX(), ", ", r.getY());
        CHECK(ride.mission->isMissionCompletedFlag());
        CHECK(time < ride.mission->getTimeLimit() * 0.6f);
    }
}
