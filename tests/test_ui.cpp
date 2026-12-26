#include "doctest.h"
#include "../include/Ui.h"

using namespace KUET;

namespace {
    sf::Event moveTo(int x, int y) { return sf::Event::MouseMoved{{x, y}}; }
    sf::Event down(int x, int y, sf::Mouse::Button b = sf::Mouse::Button::Left) {
        return sf::Event::MouseButtonPressed{b, {x, y}};
    }
    sf::Event up(int x, int y, sf::Mouse::Button b = sf::Mouse::Button::Left) {
        return sf::Event::MouseButtonReleased{b, {x, y}};
    }
    sf::FloatRect rect(float x, float y, float w, float h) { return sf::FloatRect({x, y}, {w, h}); }
    const int None = Ui::Hotspots::None;
}

TEST_CASE("a click counts when the button goes down and up on the same area") {
    Ui::Hotspots spots;
    spots.add(1, rect(10, 10, 100, 40));
    spots.add(2, rect(200, 10, 100, 40));

    CHECK(spots.handle(down(50, 30)) == None);
    CHECK(spots.isPressed(1));
    CHECK(spots.handle(up(60, 30)) == 1);
    CHECK_FALSE(spots.isPressed(1));

    // Sliding off the button cancels the click
    spots.handle(down(50, 30));
    CHECK(spots.handle(up(250, 30)) == None);
    spots.handle(down(5, 5));
    CHECK(spots.handle(up(50, 30)) == None);
}

TEST_CASE("only the left mouse button clicks") {
    Ui::Hotspots spots;
    spots.add(1, rect(0, 0, 100, 40));
    CHECK(spots.handle(down(50, 30, sf::Mouse::Button::Right)) == None);
    CHECK(spots.handle(up(50, 30, sf::Mouse::Button::Right)) == None);
}

TEST_CASE("an area added later lies on top") {
    Ui::Hotspots spots;
    spots.add(1, rect(0, 0, 400, 50));
    spots.add(2, rect(340, 0, 60, 50));
    spots.handle(down(370, 20));
    CHECK(spots.handle(up(370, 20)) == 2);
}

TEST_CASE("areas from a screen that is no longer drawn can't be clicked") {
    Ui::Hotspots spots;
    spots.add(1, rect(0, 0, 100, 40));
    spots.handle(down(50, 30));
    spots.clear();
    CHECK(spots.handle(up(50, 30)) == None);
}

TEST_CASE("hover follows the mouse and ends when it leaves the window") {
    Ui::Hotspots spots;
    spots.add(1, rect(0, 0, 100, 40));
    CHECK(spots.hovered() == None);
    spots.handle(moveTo(50, 30));
    CHECK(spots.hovered() == 1);
    spots.handle(moveTo(150, 30));
    CHECK(spots.hovered() == None);
    spots.handle(moveTo(50, 30));
    spots.handle(sf::Event::MouseLeft{});
    CHECK(spots.hovered() == None);
}

TEST_CASE("menus keep their size in large windows and shrink to fit small ones") {
    const sf::Vector2f needed(900.f, 800.f);
    CHECK(Ui::fitView({1820, 980}, needed).getSize() == sf::Vector2f(1820.f, 980.f));

    for (sf::Vector2u window : {sf::Vector2u(1266, 668), sf::Vector2u(700, 900), sf::Vector2u(1, 1)}) {
        const sf::Vector2f shown = Ui::fitView(window, needed).getSize();
        CHECK(shown.x >= needed.x - 1.f);
        CHECK(shown.y >= needed.y - 1.f);
    }
    // A 4K window enlarges the menu instead of leaving it tiny in the middle
    CHECK(Ui::fitView({3740, 2060}, needed).getSize().y == doctest::Approx(1000.f));

    // Same proportions as the window, so nothing looks stretched
    const sf::Vector2f shown = Ui::fitView({1266, 668}, needed).getSize();
    CHECK(shown.x / shown.y == doctest::Approx(1266.f / 668.f).epsilon(0.01));
}

TEST_CASE("panels over a mission are enlarged only as far as they fit") {
    const sf::Vector2f window(1800.f, 900.f);
    CHECK(Ui::zoomView(window, {600.f, 300.f}, 1.5f).getSize() == sf::Vector2f(1200.f, 600.f));
    CHECK(Ui::zoomView(window, {600.f, 900.f}, 1.5f).getSize() == window);
    CHECK(Ui::zoomView(window, {600.f, 1800.f}, 1.f).getSize() == sf::Vector2f(3600.f, 1800.f));
}
