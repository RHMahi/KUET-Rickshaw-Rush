#include "doctest.h"
#include "../include/Missions.h"
#include "../include/MissionFlow.h"

using namespace KUET;

// Mission rules are pure logic; these tests drive them without a window.
// (Rickshaw::update reads the keyboard, so it is never called here.)

TEST_CASE("story mission table matches the documented campaign") {
    Mission1 m1; Mission2 m2; Mission3 m3; Mission4 m4; Mission5 m5;
    PassengerMission* ms[5] = {&m1, &m2, &m3, &m4, &m5};
    const int fares[5] = {50, 75, 60, 80, 150};
    const float times[5] = {60.f, 50.f, 55.f, 40.f, 70.f};
    const float tx[5] = {992.f, 1197.f, 1416.f, 680.f, 1805.f};
    const float ty[5] = {775.f, 227.f, 1210.f, 1275.f, 1370.f};
    for (int i = 0; i < 5; ++i) {
        CAPTURE(i);
        CHECK(ms[i]->getFareReward() == fares[i]);
        CHECK(ms[i]->getTimeLimit() == doctest::Approx(times[i]));
        CHECK(ms[i]->getTargetX() == doctest::Approx(tx[i]));
        CHECK(ms[i]->getTargetY() == doctest::Approx(ty[i]));
    }
    CHECK(m2.getRequirementText().find("[No Damage]") != std::string::npos);
    CHECK(m3.getRequirementText().find("[Fuel > 50%]") != std::string::npos);
    CHECK(m4.getRequirementText().find("[No Boost]") != std::string::npos);
    CHECK(m5.getRequirementText() == "[Time: 70s] [No Damage] [Fuel > 40%] [No Boost] ");
}

TEST_CASE("Start resets the mission") {
    Rickshaw r(1805.f, 1370.f);
    Mission1 m;
    m.Start(&r);
    CHECK(m.getStatus() == 1);
    CHECK_FALSE(m.isPassengerPicked());
    CHECK_FALSE(m.isTimerStarted());
    CHECK(m.getTimeLeft() == doctest::Approx(60.f));
    CHECK(m.getDialogue().find("Rahim") != std::string::npos);
}

TEST_CASE("timer only runs after pickup, and running out fails the mission") {
    Rickshaw r(1805.f, 1370.f);
    Mission1 m;
    m.Start(&r);
    m.Update(30.f, &r);
    CHECK(m.getTimeLeft() == doctest::Approx(60.f));
    CHECK(m.getStatus() == 1);

    m.setPassengerPicked();
    CHECK(m.isTimerStarted());
    m.Update(20.f, &r);
    CHECK(m.getTimeLeft() == doctest::Approx(40.f));
    m.Update(41.f, &r);
    CHECK(m.getStatus() == 3);
    CHECK(m.getDialogue() == "Time's up! Mission Failed!");   // shown on the result panel
}

TEST_CASE("arriving within 100 px completes the mission, then status 2 after 3 s") {
    Rickshaw r(1805.f, 1370.f);
    Mission1 m;
    m.Start(&r);
    m.setPassengerPicked();

    r.placeAt(992.f + 101.f, 775.f);
    m.Update(0.1f, &r);
    CHECK_FALSE(m.isMissionCompletedFlag());

    r.placeAt(992.f + 99.f, 775.f);
    m.Update(0.1f, &r);
    CHECK(m.isMissionCompletedFlag());
    CHECK(m.isPassengerDropped());
    CHECK(m.getStatus() == 1);
    m.Update(3.1f, &r);
    CHECK(m.getStatus() == 2);
}

TEST_CASE("No Damage rule") {
    Rickshaw r(0.f, 0.f);
    Mission2 m;
    m.Start(&r);
    m.setPassengerPicked();
    m.recordDamage(5);
    r.placeAt(m.getTargetX(), m.getTargetY());
    m.Update(0.1f, &r);
    CHECK(m.getStatus() == 3);
    CHECK_FALSE(m.isMissionCompletedFlag());

    m.Start(&r);  // retry starts clean
    m.setPassengerPicked();
    m.Update(0.1f, &r);
    CHECK(m.isMissionCompletedFlag());
}

TEST_CASE("Fuel rule compares the percentage of the tank with the threshold") {
    Rickshaw r(0.f, 0.f);
    Mission3 m;                  // needs Fuel > 50%

    // Base 100-unit tank with 49 left: 49% -> fail
    m.Start(&r);
    m.setPassengerPicked();
    r.placeAt(m.getTargetX(), m.getTargetY());
    r.setMaxFuel(49.f);          // clamps current fuel to 49
    r.setMaxFuel(100.f);
    CHECK(r.getFuelPercent() == doctest::Approx(49.f));
    m.Update(0.1f, &r);
    CHECK(m.getStatus() == 3);

    // Full base tank -> pass
    r.refillFuel();
    m.Start(&r);
    m.setPassengerPicked();
    m.Update(0.1f, &r);
    CHECK(m.isMissionCompletedFlag());
}

TEST_CASE("Fuel rule with an upgraded tank uses the percentage, not raw units") {
    Rickshaw r(0.f, 0.f);
    Mission3 m;                  // needs Fuel > 50%

    // 100 units in a 250-unit tank is only 40% -> fail
    r.setMaxFuel(250.f);
    CHECK(r.getFuel() == doctest::Approx(100.f));
    CHECK(r.getFuelPercent() == doctest::Approx(40.f));
    m.Start(&r);
    m.setPassengerPicked();
    r.placeAt(m.getTargetX(), m.getTargetY());
    m.Update(0.1f, &r);
    CHECK(m.getStatus() == 3);

    // 130 units in a 250-unit tank is 52% -> pass
    r.refillFuel();
    r.setMaxFuel(130.f);
    r.setMaxFuel(250.f);
    CHECK(r.getFuelPercent() == doctest::Approx(52.f));
    m.Start(&r);
    m.setPassengerPicked();
    m.Update(0.1f, &r);
    CHECK(m.isMissionCompletedFlag());
}

TEST_CASE("No Boost rule") {
    Rickshaw r(0.f, 0.f);
    Mission4 m;
    m.Start(&r);
    m.setPassengerPicked();
    m.recordBoost();
    r.placeAt(m.getTargetX(), m.getTargetY());
    m.Update(0.1f, &r);
    CHECK(m.getStatus() == 3);
}

TEST_CASE("Mission 5 needs every rule at once") {
    Rickshaw r(0.f, 0.f);
    Mission5 m;
    m.Start(&r);
    m.setPassengerPicked();
    r.placeAt(m.getTargetX(), m.getTargetY());
    m.Update(0.1f, &r);
    CHECK(m.isMissionCompletedFlag());
}

TEST_CASE("custom missions keep the builder's choices") {
    Rickshaw r(0.f, 0.f);
    CustomMission c(100.f, 200.f, 900.f, 800.f, 340, 45.f, "Rider", "Drop");
    CHECK(c.getPickupX() == doctest::Approx(100.f));
    CHECK(c.getPickupY() == doctest::Approx(200.f));
    CHECK(c.getTargetX() == doctest::Approx(900.f));
    CHECK(c.getFareReward() == 340);
    CHECK(c.getTimeLimit() == doctest::Approx(45.f));
    c.Start(&r);
    c.setPassengerPicked();
    r.placeAt(900.f, 800.f);
    c.Update(0.1f, &r);
    CHECK(c.isMissionCompletedFlag());
}

TEST_CASE("story mission index guard (mission 5 retry crash)") {
    CHECK(isStoryMissionIndex(0, 5));
    CHECK(isStoryMissionIndex(4, 5));
    CHECK_FALSE(isStoryMissionIndex(5, 5));   // after the final mission
    CHECK_FALSE(isStoryMissionIndex(-1, 5));  // custom mission sentinel
    CHECK_FALSE(isStoryMissionIndex(0, 0));
}
