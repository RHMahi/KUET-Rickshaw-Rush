#include "doctest.h"
#include "TestUtil.h"
#include "../include/Auth.h"
#include "../include/SpecialMissions.h"

#include <memory>

using namespace KUET;
using Key = sf::Keyboard::Key;

namespace {
    // A logged-in driver, and a way to press keys on a menu screen
    struct MenuFixture {
        TempDir dir;
        std::string users = dir.file("users.txt");

        MenuFixture() {
            AuthManager::logout();
            AuthManager::setUsersFile(users);
            REQUIRE(AuthManager::registerUser("driver1", "pw"));
            REQUIRE(AuthManager::loginUser("driver1", "pw"));
        }
        ~MenuFixture() { AuthManager::logout(); AuthManager::setUsersFile("users.txt"); }

        // The screen this key leads to, or null if it stays on the same one
        std::unique_ptr<ScreenState> press(ScreenState& screen, Key key) {
            sf::Event::KeyPressed event;
            event.code = key;
            ScreenState* next = screen.handleInput(event);
            return std::unique_ptr<ScreenState>(next == &screen ? nullptr : next);
        }
        void press(ScreenState& screen, Key key, int times) {
            for (int i = 0; i < times; ++i) CHECK_FALSE(press(screen, key));
        }
        // The mission a key starts, or -1
        int missionFrom(DashboardScreen& screen, Key key) {
            auto next = press(screen, key);
            auto* playing = dynamic_cast<PlayingScreen*>(next.get());
            return playing ? playing->getSelectedMission() : -1;
        }
        UserProfile& user() { return AuthManager::getCurrentUser(); }
    };
}

TEST_CASE_FIXTURE(MenuFixture, "number keys start unlocked missions only") {
    DashboardScreen dashboard;
    CHECK(missionFrom(dashboard, Key::Num1) == 0);
    CHECK(missionFrom(dashboard, Key::Numpad1) == 0);
    CHECK(missionFrom(dashboard, Key::Num2) == -1);
    REQUIRE(AuthManager::saveProgress(50, 2, 50));
    CHECK(missionFrom(dashboard, Key::Num2) == 1);
    CHECK(missionFrom(dashboard, Key::Numpad3) == -1);
    CHECK(missionFrom(dashboard, Key::Num0) == -1);
    CHECK(missionFrom(dashboard, Key::Num6) == -1);
}

TEST_CASE_FIXTURE(MenuFixture, "the dashboard opens the garage and the mission builder") {
    DashboardScreen dashboard;
    CHECK(dynamic_cast<UpgradeScreen*>(press(dashboard, Key::U).get()));
    CHECK(dynamic_cast<UpgradeScreen*>(press(dashboard, Key::G).get()));
    CHECK(dynamic_cast<CustomMissionScreen*>(press(dashboard, Key::C).get()));
}

TEST_CASE_FIXTURE(MenuFixture, "special rides open together, after the fifth mission") {
    DashboardScreen dashboard;
    auto page = press(dashboard, Key::S);
    REQUIRE(dynamic_cast<SpecialScreen*>(page.get()));      // they can be looked at before
    CHECK(std::string(page->name()) == "Special");
    REQUIRE(AuthManager::saveProgress(0, 5, 0));             // four done
    CHECK_FALSE(user().hasSpecials());
    for (Key key : {Key::Num1, Key::Num6, Key::Numpad3}) press(*page, key, 1);
    REQUIRE(AuthManager::saveProgress(0, 6, 0));             // the fifth
    CHECK(user().hasSpecials());

    const Key keys[] = {Key::Num1, Key::Num2, Key::Num3, Key::Num4, Key::Num5, Key::Numpad6};
    for (int i = 0; i < SpecialRideCount; ++i) {
        auto next = press(*page, keys[i]);
        auto* ride = dynamic_cast<PlayingScreen*>(next.get());
        REQUIRE(ride);
        REQUIRE(ride->getSpecial());
        CHECK(*ride->getSpecial() == (SpecialRide)i);
        CHECK_FALSE(ride->isCustomMission());
        CHECK(ride->getSelectedMission() == -1);             // no story mission
    }
    press(*page, Key::Num7, 1);
    press(*page, Key::Num0, 1);
    CHECK(dynamic_cast<DashboardScreen*>(press(*page, Key::Escape).get()));
    CHECK_FALSE(PlayingScreen(2).getSpecial());
}

TEST_CASE_FIXTURE(MenuFixture, "garage upgrades cost more each level and stop at the last one") {
    UpgradeScreen garage;
    user().addEarnings(1700);
    press(garage, Key::Num1, 1);
    CHECK(user().getTotalEarnings() == 1400);
    press(garage, Key::Numpad1, 1);
    CHECK(user().getTotalEarnings() == 900);
    press(garage, Key::Num1, 2);                 // level 3, then nothing left to buy
    CHECK(user().getSpeedUpgrade() == 3);
    CHECK(user().getTotalEarnings() == 100);
    press(garage, Key::Num2, 1);                 // 200 TK: too expensive
    CHECK(user().getFuelUpgrade() == 0);
    CHECK(user().getTotalEarnings() == 100);
}

TEST_CASE_FIXTURE(MenuFixture, "the paint already on the rickshaw is never sold again") {
    UpgradeScreen garage;
    user().addEarnings(500);
    press(garage, Key::Num5, 1);                 // yellow, the starting colour
    CHECK(user().getTotalEarnings() == 500);
    press(garage, Key::Num7, 2);
    CHECK(user().getPaintIndex() == 2);
    CHECK(user().getTotalEarnings() == 350);
}

TEST_CASE_FIXTURE(MenuFixture, "arrow keys and Enter buy the highlighted item") {
    UpgradeScreen garage;
    user().addEarnings(500);
    press(garage, Key::Enter, 1);                // nothing highlighted yet
    CHECK(user().getTotalEarnings() == 500);
    press(garage, Key::Down, 3);
    press(garage, Key::Enter, 1);
    CHECK(user().getArmorUpgrade() == 1);
    CHECK(user().getTotalEarnings() == 250);
    CHECK(dynamic_cast<DashboardScreen*>(press(garage, Key::Escape).get()));
}

TEST_CASE_FIXTURE(MenuFixture, "a custom ride needs a pickup and a destination away from it") {
    CustomMissionScreen builder;
    press(builder, Key::Enter, 1);
    press(builder, Key::Space, 1);
    press(builder, Key::Enter, 1);
    press(builder, Key::Space, 1);               // the same spot again
    press(builder, Key::Enter, 1);
    press(builder, Key::W, 40);
    press(builder, Key::Space, 1);
    auto next = press(builder, Key::Enter);
    auto* ride = dynamic_cast<PlayingScreen*>(next.get());
    REQUIRE(ride);
    CHECK(ride->isCustomMission());
    const float dx = ride->getCustomDestX() - ride->getCustomPickupX();
    const float dy = ride->getCustomDestY() - ride->getCustomPickupY();
    CHECK(dx * dx + dy * dy >= 150.f * 150.f);
}

TEST_CASE_FIXTURE(MenuFixture, "resetting the builder clears both points") {
    CustomMissionScreen builder;
    press(builder, Key::Space, 1);
    press(builder, Key::W, 40);
    press(builder, Key::Space, 1);
    press(builder, Key::Backspace, 1);
    press(builder, Key::Enter, 1);
}

TEST_CASE_FIXTURE(MenuFixture, "custom fare and time stay within their limits") {
    CustomMissionScreen builder;
    press(builder, Key::Space, 1);
    press(builder, Key::W, 40);
    press(builder, Key::Space, 1);

    press(builder, Key::Hyphen, 60);
    press(builder, Key::LBracket, 60);
    auto low = press(builder, Key::Enter);
    REQUIRE(dynamic_cast<PlayingScreen*>(low.get()));
    CHECK(dynamic_cast<PlayingScreen&>(*low).getCustomFare() == 20);
    CHECK(dynamic_cast<PlayingScreen&>(*low).getCustomTime() == doctest::Approx(10.f));

    press(builder, Key::Equal, 60);
    press(builder, Key::RBracket, 60);
    auto high = press(builder, Key::Enter);
    REQUIRE(dynamic_cast<PlayingScreen*>(high.get()));
    CHECK(dynamic_cast<PlayingScreen&>(*high).getCustomFare() == 1000);
    CHECK(dynamic_cast<PlayingScreen&>(*high).getCustomTime() == doctest::Approx(300.f));
}
