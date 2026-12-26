#include "doctest.h"
#include "SpecialDriver.h"
#include "../include/Scenery.h"
#include <set>
#include <string>

using namespace KUET;
using Kind = CampusHazard::Kind;
using Point = sf::Vector2f;

namespace {
    // A special ride with everything main.cpp does around it, but no window
    struct TestDrive {
        std::unique_ptr<SpecialMission> ride;
        Rickshaw rickshaw{0.f, 0.f};
        SpecialDriver driver;
        std::vector<CampusHazard> hazards = buildCampusHazards();
        const std::vector<sf::FloatRect> walls = buildCampusWalls();
        float seconds = 0.f, sinceBump = 9.f;
        int bumps = 0;

        explicit TestDrive(SpecialRide which, bool careful = true, float gears = 1.f) : ride(makeSpecial(which, 0)) {
            driver.careful = careful;
            rickshaw.setRoads(buildCampusRoads());
            rickshaw.setSpeedMult(gears);
            ride->Start(&rickshaw);
            hazards.insert(hazards.end(), ride->hazards().begin(), ride->hazards().end());
            rickshaw.setGrip(ride->rain() > 0.f ? 0.4f : 1.f);
        }
        bool failed() const { return ride->getStatus() == 3; }
        bool finished() const { return ride->isMissionCompletedFlag(); }
        std::string words() const { return ride->getDialogue(); }

        void pickUp() {
            ride->person().pickUp();
            ride->setPassengerPicked();
        }
        void step(Point direction, float dt = 1.f / 60.f) {
            seconds += dt;
            sinceBump += dt;
            rickshaw.drive(dt, ride->isHeld() ? Point() : direction, false);
            const float before = rickshaw.getSpeed();
            for (const auto& wall : walls) rickshaw.pushOutOf(wall);
            if (before - rickshaw.getSpeed() > SpecialMission::HardKnock) ride->knocked();
            const auto* hazard = sinceBump > 1.f ? hazardUnder(rickshaw, hazards, SpecialMission::GentleSpeed) : nullptr;
            if (hazard) {
                rickshaw.hitBump();
                sinceBump = 0.f;
                ++bumps;
                ride->bumped(*hazard);
            }
            ride->Update(dt, &rickshaw);
        }
        TestDrive& play() {
            while (!failed() && !finished() && seconds < 240.f) {
                if (SpecialDriver::shouldPickUp(*ride, rickshaw)) pickUp();
                step(driver.steer(*ride, rickshaw, hazards));
            }
            return *this;
        }
        void wait(float time) {
            for (float t = 0.f; t < time && !failed() && !finished(); t += 1.f / 60.f) step({});
        }
        // Puts the rickshaw somewhere, standing still
        void moveTo(Point at) { rickshaw.placeAt(at.x, at.y); }
    };
}

TEST_CASE("a careful driver can finish every special ride but the race with standard gears") {
    for (SpecialRide which : {SpecialRide::Exam, SpecialRide::Tea, SpecialRide::Rain, SpecialRide::Night, SpecialRide::Vip}) {
        TestDrive drive(which);
        drive.play();
        CAPTURE(std::string(specialInfo(which).name));
        CAPTURE(drive.words());
        CHECK(drive.finished());
        CHECK(drive.ride->stars() >= 1);
        CHECK(drive.ride->stars() <= 3);
        CHECK(drive.ride->getFareReward() > 0);
        CHECK(drive.ride->getFareReward() <= specialInfo(which).fare);
    }
}

TEST_CASE("every special ride needs its own way of driving") {
    // Speed wins the first ride and the race...
    CHECK(TestDrive(SpecialRide::Exam, false).play().ride->stars() == 3);
    CHECK(TestDrive(SpecialRide::Race, false).play().finished());
    CHECK(TestDrive(SpecialRide::Race, true).play().failed());
    // ...but not where something can spill, get wet or be shaken
    TestDrive hasty(SpecialRide::Tea, false), calm(SpecialRide::Tea, true);
    CHECK(hasty.play().ride->getFareReward() < calm.play().ride->getFareReward());
    CHECK(calm.ride->stars() == 3);
    CHECK(hasty.ride->stars() < 3);
    CHECK(TestDrive(SpecialRide::Rain, false).play().failed());
    CHECK(TestDrive(SpecialRide::Vip, false).play().failed());
    CHECK(TestDrive(SpecialRide::Vip, true).play().ride->stars() == 3);
}

TEST_CASE("a special ride can be played again from the start") {
    for (int i = 0; i < SpecialRideCount; ++i) {
        TestDrive drive((SpecialRide)i, i == 0 || i == 3 ? false : true);
        const Point start(drive.rickshaw.getX(), drive.rickshaw.getY());
        drive.play();
        const bool finished = drive.finished();
        const int stars = drive.ride->stars();
        const float left = drive.ride->getTimeLeft();
        CAPTURE(std::string(specialInfo((SpecialRide)i).name));
        CHECK(finished);

        drive.ride->Start(&drive.rickshaw);
        CHECK(Point(drive.rickshaw.getX(), drive.rickshaw.getY()) == start);
        CHECK(drive.ride->stars() == 0);
        CHECK_FALSE(drive.finished());
        CHECK(drive.ride->getFareReward() == specialInfo((SpecialRide)i).fare);
        CHECK(drive.ride->getTimeLeft() == doctest::Approx(drive.ride->getTimeLimit()));
        drive.driver = SpecialDriver();
        drive.driver.careful = i != 0 && i != 3;
        drive.seconds = 0.f;
        drive.sinceBump = 9.f;
        drive.play();
        CHECK(drive.finished() == finished);
        if (i == (int)SpecialRide::Race) continue;       // two rickshaws never race the same way twice
        CHECK(drive.ride->stars() == stars);
        CHECK(drive.ride->getTimeLeft() == doctest::Approx(left).epsilon(0.1));
    }
}

TEST_CASE("the clock of a special ride starts at the pickup and says why it ran out") {
    const std::pair<SpecialRide, const char*> late[] = {
        {SpecialRide::Exam, "gate"}, {SpecialRide::Tea, "cold"}, {SpecialRide::Rain, "Time"},
        {SpecialRide::Night, "locked"}, {SpecialRide::Vip, "ceremony"}};
    for (const auto& [which, word] : late) {
        TestDrive drive(which);
        drive.wait(5.f);
        CHECK(drive.ride->getTimeLeft() == doctest::Approx((float)specialInfo(which).seconds));
        drive.pickUp();
        drive.wait(specialInfo(which).seconds + 1.f);
        CHECK(drive.failed());
        CHECK(drive.words().find(word) != std::string::npos);
        CHECK(drive.words().rfind("Failed: ", 0) == 0);
    }
}

TEST_CASE("the exam gate opens only for the admit card") {
    TestDrive drive(SpecialRide::Exam);
    auto& exam = static_cast<ExamRide&>(*drive.ride);
    drive.pickUp();
    drive.wait(0.1f);
    const Point hall(exam.getTargetX(), exam.getTargetY());
    CHECK(exam.people()[1]->isPicked());             // Rafi isn't there yet
    drive.moveTo(hall);
    drive.wait(1.f);                                 // the card is missing
    CHECK_FALSE(drive.finished());
    CHECK(exam.friendIsWaiting());
    CHECK_FALSE(exam.people()[1]->isPicked());
    drive.moveTo(exam.friendAt());
    drive.wait(0.1f);
    CHECK_FALSE(exam.friendIsWaiting());
    CHECK(Point(exam.getTargetX(), exam.getTargetY()) == hall);
    drive.moveTo(hall);
    drive.wait(0.1f);
    CHECK(drive.finished());
}

TEST_CASE("tea stays in the glass on a smooth ride and spills on a rough one") {
    TestDrive drive(SpecialRide::Tea);
    auto& tea = static_cast<TeaRide&>(*drive.ride);
    drive.pickUp();
    drive.wait(1.f);
    CHECK(tea.tea() == doctest::Approx(1.f));
    // Full speed, then standing on the brakes, over and over
    for (int i = 0; i < 4; ++i) {
        for (int f = 0; f < 60; ++f) drive.step({i % 2 ? 1.f : -1.f, 0.f});
        for (int f = 0; f < 20; ++f) drive.step({i % 2 ? -1.f : 1.f, 0.f});
    }
    CHECK(tea.tea() < 0.9f);
    const float before = tea.tea();
    tea.bumped({Kind::Pothole, {}, 15});
    CHECK(tea.tea() == doctest::Approx(before - 0.18f));
    for (int i = 0; i < 5; ++i) tea.bumped({Kind::Pothole, {}, 15});
    CHECK(drive.failed());
}

TEST_CASE("the third pothole in the rain is one too many") {
    TestDrive drive(SpecialRide::Rain);
    auto& rain = *drive.ride;
    rain.bumped({Kind::Pothole, {}, 15});            // before the pickup it doesn't count
    drive.pickUp();
    drive.wait(0.1f);
    rain.bumped({Kind::Breaker, {}, 5});             // speed breakers don't splash
    CHECK(rain.meter().value == "3 of 3");
    rain.bumped({Kind::Pothole, {}, 15});
    rain.bumped({Kind::Pothole, {}, 15});
    CHECK_FALSE(drive.failed());
    CHECK(rain.meter().value == "1 of 3");
    rain.bumped({Kind::Pothole, {}, 15});
    CHECK(drive.failed());
}

TEST_CASE("in the race nobody moves before Go, and three passengers win") {
    TestDrive drive(SpecialRide::Race);
    auto& race = static_cast<RaceRide&>(*drive.ride);
    const Point start(drive.rickshaw.getX(), drive.rickshaw.getY());
    CHECK(race.isHeld());
    for (int i = 0; i < 120; ++i) drive.step({-1.f, 0.f});
    CHECK(Point(drive.rickshaw.getX(), drive.rickshaw.getY()) == start);
    CHECK(race.rival().getSpeed() == 0.f);
    CHECK(race.getTimeLeft() == doctest::Approx(race.getTimeLimit()).epsilon(0.05));
    drive.wait(2.f);
    CHECK_FALSE(race.isHeld());
    // Being there first counts, however it was done
    std::set<std::string> names;
    while (!drive.finished() && !drive.failed()) {
        drive.wait(0.1f);
        if (!race.hasStop()) continue;
        names.insert(race.getPassengerName());
        drive.moveTo({race.getTargetX(), race.getTargetY()});
    }
    CHECK(drive.finished());
    CHECK(race.won() == RaceRide::Goal);
    CHECK(race.lost() == 0);
    CHECK(race.stars() == 3);
    CHECK(names.size() == 3);                        // never the same passenger twice
}

TEST_CASE("without a rider in its way the rival wins the race by itself") {
    for (float gears : {1.f, 1.45f}) {
        TestDrive drive(SpecialRide::Race, true, gears);
        drive.wait(150.f);
        CHECK(drive.failed());
        CHECK(static_cast<RaceRide&>(*drive.ride).lost() == RaceRide::Goal);
        CHECK(drive.words().find("Kuddus") != std::string::npos);
    }
}

TEST_CASE("the three halls can be reached in any order") {
    TestDrive drive(SpecialRide::Night);
    auto& night = static_cast<NightRide&>(*drive.ride);
    drive.pickUp();
    drive.wait(0.1f);
    std::vector<Point> stops;
    for (const auto& hall : night.halls()) stops.push_back(hall.at);
    REQUIRE(stops.size() == 3);
    for (int i : {2, 0, 1}) {
        CHECK_FALSE(drive.finished());
        drive.moveTo(stops[i]);
        drive.wait(0.1f);
        CHECK(night.halls()[i].done);
    }
    CHECK(drive.finished());
    CHECK(night.stars() == 3);
}

TEST_CASE("bumps in the night cost money and stars") {
    TestDrive drive(SpecialRide::Night);
    auto& night = static_cast<NightRide&>(*drive.ride);
    drive.pickUp();
    drive.wait(0.1f);
    night.bumped({Kind::Pothole, {}, 15});
    for (const auto& hall : std::vector<RideStop>(night.halls())) {
        drive.moveTo(hall.at);
        drive.wait(0.1f);
    }
    REQUIRE(drive.finished());
    CHECK(night.getFareReward() == specialInfo(SpecialRide::Night).fare - 15);
    CHECK(night.stars() == 2);
}

TEST_CASE("one jolt ends the tour of the chief guest, a gentle roll over a speed breaker doesn't") {
    for (Kind kind : {Kind::Pothole, Kind::Breaker}) {
        TestDrive drive(SpecialRide::Vip);
        drive.pickUp();
        drive.wait(0.1f);
        drive.ride->bumped({kind, {}, 5});
        CHECK(drive.failed());
    }
    TestDrive drive(SpecialRide::Vip);
    drive.pickUp();
    drive.wait(0.1f);
    drive.ride->knocked();
    CHECK(drive.failed());
}

TEST_CASE("a photo needs a rickshaw that stands still") {
    TestDrive drive(SpecialRide::Vip);
    auto& vip = static_cast<VipRide&>(*drive.ride);
    drive.pickUp();
    drive.wait(0.1f);
    const Point sight = vip.sights()[0].at;
    drive.moveTo(sight);
    drive.wait(1.f);
    CHECK_FALSE(vip.sights()[0].done);
    CHECK(vip.posing() > 0.5f);
    drive.moveTo(sight + Point(300.f, 0.f));         // left too early
    drive.wait(1.f);
    CHECK(vip.posing() == 0.f);
    drive.moveTo(sight);
    drive.wait(1.7f);
    CHECK(vip.sights()[0].done);
}

TEST_CASE("speed breakers forgive a slow roll, potholes hardly anything") {
    const std::vector<CampusHazard> breaker = {{Kind::Breaker, {1000.f, 855.f}, 5, {16.f, 62.f}}};
    const std::vector<CampusHazard> pothole = {{Kind::Pothole, {1000.f, 855.f}, 15, {60.f, 60.f}}};
    const std::vector<CampusHazard> puddle = {{Kind::Puddle, {1000.f, 855.f}, 0, {60.f, 60.f}}};
    Rickshaw rickshaw(1100.f, 855.f);
    auto rollOver = [&](const std::vector<CampusHazard>& road, float speed) {
        rickshaw.placeAt(1100.f, 855.f);
        for (int i = 0; i < 600 && rickshaw.getX() > 900.f; ++i) {
            rickshaw.drive(1.f / 60.f, {rickshaw.getSpeed() < speed ? -1.f : 0.f, 0.f}, false);
            if (hazardUnder(rickshaw, road, SpecialMission::GentleSpeed)) return true;
        }
        return false;
    };
    CHECK_FALSE(rollOver(breaker, 70.f));
    CHECK(rollOver(breaker, 1000.f));
    CHECK(rollOver(pothole, 70.f));
    CHECK_FALSE(rollOver(puddle, 1000.f));
}

TEST_CASE("every place of a special ride can be reached, and no pothole blocks a road") {
    for (int i = 0; i < SpecialRideCount; ++i) {
        TestDrive drive((SpecialRide)i);
        CAPTURE(std::string(specialInfo((SpecialRide)i).name));
        std::vector<sf::FloatRect> around;
        for (const auto& hazard : drive.hazards)
            if (hazard.kind == Kind::Pothole) around.push_back(hazard.area());
        const Point start(drive.rickshaw.getX(), drive.rickshaw.getY());
        std::vector<Point> places = {{drive.ride->getTargetX(), drive.ride->getTargetY()}};
        if (auto* night = dynamic_cast<NightRide*>(drive.ride.get()))
            for (const auto& hall : night->halls()) places.push_back(hall.at);
        if (auto* vip = dynamic_cast<VipRide*>(drive.ride.get()))
            for (const auto& sight : vip->sights()) places.push_back(sight.at);
        if (auto* exam = dynamic_cast<ExamRide*>(drive.ride.get())) places.push_back(exam->friendAt());
        if (i == (int)SpecialRide::Race) places.clear();      // tested by racing
        for (Point place : places) {
            const auto way = CampusPaths::get().way(start, place, around);
            REQUIRE_FALSE(way.empty());
            CHECK((way.back() - place).length() < 40.f);
        }
    }
}

TEST_CASE("the headlight reaches ahead, not back, and lamps go out with the electricity") {
    Rickshaw rickshaw(1000.f, 855.f);
    rickshaw.placeAt(1000.f, 855.f, 0.f);            // looking right
    CHECK(Scenery::darknessAt({1150.f, 855.f}, rickshaw, {}, 1.f) < 0.3f);
    CHECK(Scenery::darknessAt({850.f, 855.f}, rickshaw, {}, 1.f) > 0.9f);
    CHECK(Scenery::darknessAt({1000.f, 1005.f}, rickshaw, {}, 1.f) > 0.9f);
    const std::vector<Point> lamps = {{500.f, 460.f}};
    CHECK(Scenery::darknessAt({504.f, 500.f}, rickshaw, lamps, 1.f) < 0.3f);
    CHECK(Scenery::darknessAt({504.f, 500.f}, rickshaw, lamps, 0.f) > 0.9f);
}
