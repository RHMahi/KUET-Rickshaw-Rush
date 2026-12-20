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

TEST_CASE("armor upgrades reduce damage") {
    Rickshaw r(0.f, 0.f);
    int reported = 0;
    r.setDamageCallback([&](int d) { reported += d; });

    r.setArmorMult(1.0f - 3 * 0.20f);   // garage level 3 (as main.cpp applies it)
    r.takeDamage(15);                   // pothole
    CHECK(r.getHealth() == 94);
    CHECK(reported == 6);               // missions see the reduced damage

    r.setArmorMult(1.0f - 1 * 0.20f);   // level 1
    r.takeDamage(5);                    // speed breaker
    CHECK(r.getHealth() == 90);
}

TEST_CASE("an armored hit still costs at least 1 point") {
    Rickshaw r(0.f, 0.f);
    r.setArmorMult(0.0f);
    r.takeDamage(5);
    CHECK(r.getHealth() == 99);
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
