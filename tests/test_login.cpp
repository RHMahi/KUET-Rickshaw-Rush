#include "doctest.h"
#include "TestUtil.h"
#include "../include/Auth.h"

#include <memory>

using namespace KUET;
using Form = LoginScreen::Form;
using Field = LoginScreen::Field;
using Status = LoginScreen::Status;
using Key = sf::Keyboard::Key;

namespace {
    // Drives the login screen with the events a keyboard sends
    struct LoginFixture {
        TempDir dir;
        std::string users = dir.file("users.txt");
        LoginScreen screen;

        LoginFixture() { AuthManager::logout(); AuthManager::setUsersFile(users); }
        ~LoginFixture() { AuthManager::logout(); AuthManager::setUsersFile("users.txt"); }

        void type(const std::string& text) {
            for (char c : text) CHECK(screen.handleInput(sf::Event::TextEntered{(char32_t)c}) == &screen);
        }
        void press(Key key, bool shift = false) {
            sf::Event::KeyPressed event;
            event.code = key;
            event.shift = shift;
            CHECK(screen.handleInput(event) == &screen);
        }
        // Runs frames until the screen changes; null if it never does
        std::unique_ptr<ScreenState> run(int frames = 120) {
            for (int i = 0; i < frames; ++i) {
                ScreenState* next = screen.update(1.f / 60.f);
                if (next != &screen) return std::unique_ptr<ScreenState>(next);
            }
            return nullptr;
        }
        bool opensDashboard() { return dynamic_cast<DashboardScreen*>(run().get()) != nullptr; }
    };
}

TEST_CASE_FIXTURE(LoginFixture, "registering creates the account, logs in and opens the dashboard") {
    press(Key::Right);
    REQUIRE(screen.getForm() == Form::Register);
    type("driver1");
    press(Key::Enter);                      // goes on to the next empty field
    CHECK(screen.getField() == Field::Password);
    type("pw one");
    press(Key::Enter);
    CHECK(screen.getField() == Field::Again);
    type("pw one");
    press(Key::Enter);
    CHECK(screen.getStatus() == Status::Working);
    CHECK_FALSE(AuthManager::userExists("driver1"));   // the label is shown first
    CHECK(opensDashboard());
    CHECK(screen.getStatus() == Status::Done);
    CHECK(AuthManager::checkIsLoggedIn());
    CHECK(AuthManager::getCurrentUser().getUsername() == "driver1");
}

TEST_CASE_FIXTURE(LoginFixture, "two different passwords don't create an account") {
    press(Key::Right);
    type("driver1");
    press(Key::Tab);
    type("one");
    press(Key::Tab);
    type("two");
    press(Key::Enter);
    CHECK(screen.getStatus() == Status::Idle);
    CHECK(screen.getMessage() == "The two passwords are different.");
    CHECK(run() == nullptr);
    CHECK_FALSE(AuthManager::userExists("driver1"));
}

TEST_CASE_FIXTURE(LoginFixture, "registering checks the username rules") {
    press(Key::Right);
    type("a b");
    press(Key::Tab);
    type("pw");
    press(Key::Tab);
    type("pw");
    press(Key::Enter);
    CHECK(screen.getStatus() == Status::Idle);
    CHECK(screen.getField() == Field::Username);
    CHECK(run() == nullptr);
    CHECK_FALSE(AuthManager::userExists("a"));
}

TEST_CASE_FIXTURE(LoginFixture, "logging in with the right password opens the dashboard") {
    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    type("driver1");
    press(Key::Tab);
    type("pw");
    press(Key::Enter);
    CHECK(opensDashboard());
    CHECK(AuthManager::checkIsLoggedIn());
}

TEST_CASE_FIXTURE(LoginFixture, "a wrong password stays on the login form") {
    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    type("driver1");
    press(Key::Tab);
    type("nope");
    press(Key::Enter);
    CHECK(run() == nullptr);
    CHECK(screen.getStatus() == Status::Idle);
    CHECK(screen.getMessage() == "Wrong password. Please try again.");
    CHECK_FALSE(AuthManager::checkIsLoggedIn());
}

TEST_CASE_FIXTURE(LoginFixture, "an unknown name is never created by logging in, but can be registered") {
    type("newname");
    press(Key::Tab);
    type("pw");
    press(Key::Enter);
    CHECK(screen.getForm() == Form::LogIn);
    CHECK_FALSE(screen.getMessage().empty());
    CHECK_FALSE(AuthManager::userExists("newname"));

    press(Key::Enter);                      // takes the offer; the name and password stay
    CHECK(screen.getForm() == Form::Register);
    CHECK(screen.getField() == Field::Again);
    type("pw");
    press(Key::Enter);
    CHECK(opensDashboard());
    CHECK(AuthManager::userExists("newname"));
}

TEST_CASE_FIXTURE(LoginFixture, "editing the name cancels the offer to register it") {
    type("typo");
    press(Key::Tab);
    type("pw");
    press(Key::Enter);
    type("x");
    CHECK(screen.getMessage().empty());
    press(Key::Enter);
    CHECK(screen.getForm() == Form::LogIn);
}

TEST_CASE_FIXTURE(LoginFixture, "registering a taken name offers to log in instead") {
    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    press(Key::Right);
    type("driver1");
    press(Key::Tab);
    type("other");
    press(Key::Enter);                      // moves to the third field
    press(Key::Enter);
    CHECK(screen.getMessage() == "\"driver1\" is already registered.");
    press(Key::Enter);
    CHECK(screen.getForm() == Form::LogIn);
    CHECK_FALSE(AuthManager::loginUser("driver1", "other"));
}

TEST_CASE_FIXTURE(LoginFixture, "Tab goes through the fields of the form, Shift+Tab goes back") {
    press(Key::Tab);
    CHECK(screen.getField() == Field::Password);
    press(Key::Tab);
    CHECK(screen.getField() == Field::Username);
    press(Key::Right);
    press(Key::Tab, true);
    CHECK(screen.getField() == Field::Again);
}

TEST_CASE_FIXTURE(LoginFixture, "typing while the account is being checked changes nothing") {
    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    type("driver1");
    press(Key::Tab);
    type("pw");
    press(Key::Enter);
    REQUIRE(screen.getStatus() == Status::Working);
    type("zzz");
    press(Key::Enter);
    press(Key::Right);
    CHECK(screen.getForm() == Form::LogIn);
    CHECK(opensDashboard());
}

namespace {
    // Stands in for the account server of the web version
    struct FakeServer : OnlineAccounts {
        Answer next = Answer::Ok;
        Account known;
        Request got;
        int asked = 0, waits = 3;
        void ask(const Request& request) override { got = request; ++asked; waits = 3; }
        Answer answer(Account& account) override {
            if (waits-- > 0) return Answer::Waiting;
            account = known;
            return next;
        }
    };
    struct OnlineFixture : LoginFixture {
        FakeServer server;
        OnlineFixture() { AuthManager::setOnlineAccounts(&server); }
        ~OnlineFixture() { AuthManager::setOnlineAccounts(nullptr); }
        void logIn(const std::string& name, const std::string& password) {
            type(name);
            press(Key::Tab);
            type(password);
            press(Key::Enter);
        }
    };
}

TEST_CASE_FIXTURE(OnlineFixture, "an account made on another device opens with its progress") {
    server.known = {"driver1", "450 4 210 1 2 0 0 3"};
    logIn("Driver1", "pw");
    CHECK(opensDashboard());
    CHECK(server.asked == 1);
    CHECK(server.got.progress.empty());
    const UserProfile& user = AuthManager::getCurrentUser();
    CHECK(user.getUsername() == "driver1");       // as it was registered
    CHECK(user.getTotalEarnings() == 450);
    CHECK(user.getUnlockedMission() == 4);
    CHECK(user.getFuelUpgrade() == 2);
    CHECK(user.getPaintIndex() == 3);
    CHECK(AuthManager::progressOf("driver1", "pw") == "450 4 210 1 2 0 0 3 0");   // the copy on this device
}

TEST_CASE_FIXTURE(OnlineFixture, "an account of this device is offered to the server") {
    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    server.known = {"driver1", "0 1 0 0 0 0 0 0"};
    logIn("driver1", "pw");
    CHECK(opensDashboard());
    CHECK(server.got.progress == "0 1 0 0 0 0 0 0 0");
}

TEST_CASE_FIXTURE(OnlineFixture, "what the server refuses is explained") {
    server.next = OnlineAccounts::Answer::WrongPassword;
    logIn("driver1", "pw");
    CHECK(run() == nullptr);
    CHECK(screen.getMessage() == "Wrong password. Please try again.");
    CHECK_FALSE(AuthManager::checkIsLoggedIn());

    server.next = OnlineAccounts::Answer::NoAccount;
    press(Key::Enter);
    CHECK(run() == nullptr);
    CHECK(screen.getMessage() == "There is no account named \"driver1\".");
    press(Key::Enter);                              // takes the offer
    CHECK(screen.getForm() == Form::Register);

    server.next = OnlineAccounts::Answer::NameTaken;
    type("pw");
    press(Key::Enter);
    CHECK(run() == nullptr);
    CHECK(screen.getMessage() == "\"driver1\" is already registered.");
    CHECK_FALSE(AuthManager::userExists("driver1"));
}

TEST_CASE_FIXTURE(OnlineFixture, "without a connection, accounts of this device still work") {
    server.next = OnlineAccounts::Answer::Unreachable;
    logIn("driver1", "pw");
    CHECK(run() == nullptr);
    CHECK(screen.getMessage() == "The account server can't be reached. Check your internet.");

    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    press(Key::Enter);
    CHECK(opensDashboard());
    CHECK(AuthManager::getCurrentUser().getUsername() == "driver1");
}

TEST_CASE_FIXTURE(OnlineFixture, "registering without a connection keeps the account on this device") {
    server.next = OnlineAccounts::Answer::Unreachable;
    press(Key::Right);
    type("driver1");
    press(Key::Tab);
    type("pw");
    press(Key::Tab);
    type("pw");
    press(Key::Enter);
    CHECK(opensDashboard());
    CHECK(server.got.registering);
    CHECK(AuthManager::userExists("driver1"));
}
