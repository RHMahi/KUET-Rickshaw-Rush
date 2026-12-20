#include "doctest.h"
#include "../include/Rickshaw.h"

using namespace KUET;

TEST_CASE("a new rickshaw starts full") {
    Rickshaw r(10.f, 20.f);
    CHECK(r.getX() == doctest::Approx(10.f));
    CHECK(r.getY() == doctest::Approx(20.f));
    CHECK(r.getHealth() == 100);
    CHECK(r.getFuel() == doctest::Approx(100.f));
    CHECK(r.getMaxFuel() == doctest::Approx(100.f));
    CHECK_FALSE(r.getHasTurbo());
}

TEST_CASE("fuel tank upgrade and refill") {
    Rickshaw r(0.f, 0.f);
    r.setMaxFuel(100.f + 3 * 50.f);   // max garage level
    r.refillFuel();
    CHECK(r.getFuel() == doctest::Approx(250.f));
    r.setMaxFuel(100.f);              // shrinking the tank clamps fuel
    CHECK(r.getFuel() == doctest::Approx(100.f));
}

TEST_CASE("damage reduces health, never below zero, and reports to missions") {
    Rickshaw r(0.f, 0.f);
    int reported = 0;
    r.setDamageCallback([&](int d) { reported += d; });
    r.takeDamage(15);
    CHECK(r.getHealth() == 85);
    CHECK(reported == 15);
    r.takeDamage(500);
    CHECK(r.getHealth() == 0);
}

TEST_CASE("current behaviour: armor does not reduce damage (Group 2 item, not yet changed)") {
    // Rickshaw::takeDamage bypasses the armor multiplier. This test pins the
    // shipped behaviour so it only changes when that fix is approved.
    Rickshaw r(0.f, 0.f);
    r.setArmorMult(0.4f);
    r.takeDamage(15);
    CHECK(r.getHealth() == 85);
}

TEST_CASE("mechanic repair restores hull and refills the (upgraded) tank") {
    Rickshaw r(0.f, 0.f);
    r.setMaxFuel(200.f);
    r.takeDamage(40);
    Mechanic::repair(r);
    CHECK(r.getHealth() == 100);
    CHECK(r.getFuel() == doctest::Approx(200.f));
}

TEST_CASE("turbo flag") {
    Rickshaw r(0.f, 0.f);
    r.setTurbo(true);
    CHECK(r.getHasTurbo());
    r.setTurbo(false);
    r = r + "Turbo";      // in-mission T key
    CHECK(r.getHasTurbo());
}
