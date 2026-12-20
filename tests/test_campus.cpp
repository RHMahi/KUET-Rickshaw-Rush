#include "doctest.h"
#include "../include/Campus.h"
#include "../include/Missions.h"

#include <algorithm>
#include <cmath>
#include <set>

using namespace KUET;

// Level-data regression tests: the campus map is the game's "level".

namespace {
    const float WORLD_W = 2000.f, WORLD_H = 1500.f;

    bool passable(const CampusBuilding& b) {
        // Same rule as the collision loop in main.cpp
        for (const char* key : {"Gate", "Library", "Minar", "Chattar", "Square"})
            if (b.name.find(key) != std::string::npos) return true;
        return false;
    }

    float distToRoadCentre(float px, float py) {
        float best = 1e9f;
        for (const auto& r : buildCampusRoads()) {
            float tx, ty;
            if (r.isVertical) {
                tx = r.x + r.width * 0.5f;
                ty = std::max(r.y, std::min(py, r.y + r.height));
            } else {
                ty = r.y + r.height * 0.5f;
                tx = std::max(r.x, std::min(px, r.x + r.width));
            }
            best = std::min(best, std::hypot(tx - px, ty - py));
        }
        return best;
    }

    bool insideSolidBuilding(float px, float py) {
        for (const auto& b : buildCampusBuildings())
            if (!passable(b) && px >= b.x && px <= b.x + b.width && py >= b.y && py <= b.y + b.height)
                return true;
        return false;
    }
}

TEST_CASE("campus has 45 uniquely named buildings inside the world") {
    auto bs = buildCampusBuildings();
    CHECK(bs.size() == 45);
    std::set<std::string> names;
    for (const auto& b : bs) {
        CAPTURE(b.name);
        names.insert(b.name);
        CHECK(b.width > 0.f);
        CHECK(b.height > 0.f);
        CHECK(b.x >= 0.f);
        CHECK(b.y >= 0.f);
        CHECK(b.x + b.width <= WORLD_W);
        CHECK(b.y + b.height <= WORLD_H);
    }
    CHECK(names.size() == bs.size());
}

TEST_CASE("the passable buildings are exactly the gates, library and monuments") {
    std::set<std::string> got;
    for (const auto& b : buildCampusBuildings())
        if (passable(b)) got.insert(b.name);
    CHECK(got == std::set<std::string>{"KUET Library", "July Chattar", "Shaheed Minar",
                                       "KUET Main Gate", "KUET 2nd Gate",
                                       "Pocket Gate (South)", "Pocket Gate (North)"});
}

TEST_CASE("road network: 11 segments inside the world, matching the README table") {
    auto rs = buildCampusRoads();
    REQUIRE(rs.size() == 11);
    for (const auto& r : rs) {
        CHECK(r.x >= 0.f);
        CHECK(r.y >= 0.f);
        CHECK(r.x + r.width <= WORLD_W);
        CHECK(r.y + r.height <= WORLD_H);
        CHECK(r.isVertical == (r.height > r.width));
    }
    CHECK(rs[0].x == 0.f);    CHECK(rs[0].y == 1400.f); CHECK(rs[0].width == 2000.f); // bottom main road
    CHECK(rs[10].x == 1060.f); CHECK(rs[10].y == 285.f); CHECK(rs[10].width == 400.f); // north connector
}

TEST_CASE("every story drop point can be reached from a road") {
    Mission1 m1; Mission2 m2; Mission3 m3; Mission4 m4; Mission5 m5;
    for (PassengerMission* m : {static_cast<PassengerMission*>(&m1), static_cast<PassengerMission*>(&m2),
                                static_cast<PassengerMission*>(&m3), static_cast<PassengerMission*>(&m4),
                                static_cast<PassengerMission*>(&m5)}) {
        CAPTURE(m->getPassengerName());
        CHECK(distToRoadCentre(m->getTargetX(), m->getTargetY()) < 100.f);  // drop radius
    }
}

TEST_CASE("story pickup points are not inside solid buildings") {
    // Passenger spawn points as placed in main.cpp
    const float px[5] = {1805.f, 948.f, 1120.f, 1390.f, 680.f};
    const float py[5] = {1370.f, 840.f, 175.f, 1170.f, 1275.f};
    for (int i = 0; i < 5; ++i) {
        CAPTURE(i);
        CHECK_FALSE(insideSolidBuilding(px[i], py[i]));
    }
}
