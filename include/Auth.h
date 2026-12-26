#ifndef AUTH_H
#define AUTH_H

#include "Ui.h"
#include <SFML/Graphics.hpp>
#include <optional>
#include <string>

namespace KUET {

    enum class SpecialRide;      // see SpecialMissions.h

    class UserProfile {
    private:
        std::string username;
        std::string passwordHash;   // Argon2id string (or a legacy record until migrated)
        int totalEarnings;
        int unlockedMission;
        int highestScore;

        // Rickshaw upgrades (persisted)
        int speedUpgrade;     // 0..3 raises top speed
        int fuelUpgrade;      // 0..3 raises fuel capacity
        int armorUpgrade;     // 0..3 reduces damage taken
        int turboUpgrade;     // 0/1 permanent turbo unlock
        int paintIndex;       // 0..4 paint scheme

        int specialStars;     // best stars of the six special rides, two bits for each

    public:
        UserProfile();
        UserProfile(std::string uname, std::string passHash, int earnings = 0, int mission = 1, int score = 0,
                    int speed = 0, int fuel = 0, int armor = 0, int turbo = 0, int paint = 0, int stars = 0);

        std::string getUsername() const;
        std::string getPasswordHash() const;
        void setPasswordHash(const std::string& h);
        int getTotalEarnings() const;
        int getUnlockedMission() const;
        int getHighestScore() const;

        int getSpeedUpgrade() const;
        int getFuelUpgrade() const;
        int getArmorUpgrade() const;
        int getTurboUpgrade() const;
        int getPaintIndex() const;

        bool hasSpecials() const;                 // open once all five story missions are done
        int getStars(SpecialRide ride) const;     // 0 = never finished, 3 = perfect
        int getAllStars() const;                  // of the six rides together
        int getPackedStars() const { return specialStars; }     // as saved

        void addEarnings(int amount);
        void spendEarnings(int amount);
        void updateUnlockedMission(int missionNumber);
        void updateHighestScore(int score);
        void setSpeedUpgrade(int v);
        void setFuelUpgrade(int v);
        void setArmorUpgrade(int v);
        void setTurboUpgrade(int v);
        void setPaintIndex(int v);
        void recordStars(SpecialRide ride, int stars);          // keeps the best
    };

    // An account server. The web version has one, so that an account works in every
    // browser; the desktop game has none and keeps accounts in users.txt alone.
    // "progress" is the numbers of a users.txt line, as text.
    class OnlineAccounts {
    public:
        enum class Answer { Waiting, Ok, WrongPassword, NoAccount, NameTaken, TooManyTries, Unreachable };
        struct Request {
            bool registering = false;
            std::string username, password;
            std::string progress;       // of the same account on this device; empty without one
        };
        struct Account { std::string username, progress; };

        virtual ~OnlineAccounts() = default;
        virtual void ask(const Request& request) = 0;       // returns at once
        virtual Answer answer(Account& account) = 0;        // called every frame until it isn't Waiting
    };

    class AuthManager {
    private:
        static OnlineAccounts* online;
        static UserProfile currentUser;
        static bool isLoggedIn;
        static std::string usersFile;

    public:
        static bool checkIsLoggedIn();
        static UserProfile& getCurrentUser();

        // Account file location (default "users.txt"; tests point it elsewhere)
        static void setUsersFile(const std::string& path);
        static const std::string& getUsersFile();

        // Rules for NEW usernames: 3-20 characters from A-Z a-z 0-9 _ . -
        // (existing accounts can still log in whatever their name).
        static bool isValidNewUsername(const std::string& username);
        static bool userExists(const std::string& username);
        static bool loginUser(const std::string& username, const std::string& password);
        static bool registerUser(const std::string& username, const std::string& password);
        // Progress of an account on this device; empty when the name or password is wrong
        static std::string progressOf(const std::string& username, const std::string& password);
        // Logs in to an account that the server knows, and keeps a copy on this device
        static bool adoptAccount(const OnlineAccounts::Account& account, const std::string& password);
        static void setOnlineAccounts(OnlineAccounts* accounts) { online = accounts; }
        static OnlineAccounts* getOnlineAccounts() { return online; }
        static bool saveProgress(int extraEarnings, int highestMissionCompleted, int currentScore);
        static bool saveUpgrades();
        // A finished special ride pays, but unlocks nothing and leaves the story score alone
        static bool saveSpecialRide(SpecialRide ride, int stars, int fare);
        static void logout();
    };

    // UI Screen States
    //
    // Mouse events reach a screen in its own coordinates (see Ui::toView).
    // handleInput and update return the screen to show next: usually this one.
    class ScreenState {
    protected:
        Ui::Hotspots spots;   // clickable areas of the last drawn frame
    public:
        virtual ~ScreenState() = default;
        virtual ScreenState* handleInput(const sf::Event& event) = 0;
        virtual ScreenState* update(float /*dt*/) { return this; }   // once per frame
        virtual void render(sf::RenderTarget& target) = 0;
        virtual const char* name() const = 0;
        // The room its layout takes up in such a window (an upright phone gets another
        // layout); smaller windows show it scaled down
        virtual sf::Vector2f neededSize(sf::Vector2u window) const = 0;
        bool mouseOnButton() const { return spots.hovered() != Ui::Hotspots::None; }
    };

    // Two forms on one panel: log in to an account, or register a new one
    class LoginScreen : public ScreenState {
    public:
        enum class Form { LogIn, Register };
        enum class Field { Username, Password, Again };
        enum class Status { Idle, Working, Done };

        ScreenState* handleInput(const sf::Event& event) override;
        ScreenState* update(float dt) override;
        void render(sf::RenderTarget& target) override;
        const char* name() const override { return "Login"; }
        sf::Vector2f neededSize(sf::Vector2u window) const override;

        Form getForm() const { return form; }
        Field getField() const { return field; }
        Status getStatus() const { return status; }
        const std::string& getMessage() const { return message; }

    private:
        enum Button { LogInTab, RegisterTab, UsernameBox, PasswordBox, AgainBox, ShowPassword, Submit, SwitchForm };

        Form form = Form::LogIn;
        Field field = Field::Username;
        Status status = Status::Idle;
        std::string uname, pass, again;
        bool showPassword = false;
        bool offerSwitch = false;     // Enter goes to the other form (unknown or taken name)
        std::string message;          // what went wrong; stays until the next edit
        int framesWaited = 0;
        bool asked = false;           // waiting for the account server
        float doneTimer = 0.0f;
        float animTimer = 0.0f;
        float cursorTimer = 0.0f;

        std::string& currentText();
        void nextField(bool backwards);
        void switchTo(Form target);
        void fail(const std::string& why, bool canSwitch = false);
        void submit();
        void askServer();
        void readServer();
        void enter();
        void finish();
    };

    class DashboardScreen : public ScreenState {
    private:
        enum Button { Mission1, Mission5 = Mission1 + 4, LogOut, Garage, CustomRide, Specials };
        bool newAccount;
        int lockedChosen = 0;         // number of the locked mission just chosen, 0 = none
        float noticeTimer = 0.0f;
        float animTimer = 0.0f;
        void drawSpecialTile(sf::RenderTarget& target, sf::Vector2f pos, sf::Vector2f size);
    public:
        explicit DashboardScreen(bool isNewAccount = false) : newAccount(isNewAccount) {}
        ScreenState* handleInput(const sf::Event& event) override;
        void render(sf::RenderTarget& target) override;
        const char* name() const override { return "Dashboard"; }
        sf::Vector2f neededSize(sf::Vector2u window) const override;
    };

    // The six special rides. They can be looked at from the start, and open together
    // when the fifth story mission is done.
    class SpecialScreen : public ScreenState {
    private:
        enum Button { Ride1, Ride6 = Ride1 + 5, Back };
        float animTimer = 0.0f;
        float noticeTimer = 0.0f;     // after choosing a locked ride
        int chimes = 0;               // locks that have fallen off so far
        // The locks fall off in front of a player who has not finished any of them yet
        static bool isOpening();
    public:
        ScreenState* handleInput(const sf::Event& event) override;
        ScreenState* update(float dt) override;
        void render(sf::RenderTarget& target) override;
        const char* name() const override { return "Special"; }
        sf::Vector2f neededSize(sf::Vector2u window) const override;
    };

    // The buttons on the panels over the game (pause, help, results). main.cpp
    // draws those panels, so it also asks which button was clicked.
    enum class PanelButton { Pause, Resume, Dashboard, Help, Quit, CloseHelp, Next, Retry, StartRide, Specials };

    class PlayingScreen : public ScreenState {
    private:
        int clicked = Ui::Hotspots::None;
        sf::View panelView;
        int selectedMission;
        bool isCustom = false;
        float cPickupX = 0, cPickupY = 0, cDestX = 0, cDestY = 0;
        int cFare = 0;
        float cTime = 0;
        std::optional<SpecialRide> special;
    public:
        PlayingScreen(int missionIdx = 0) : selectedMission(missionIdx) {}
        // Custom mission: selectedMission is sentinel -1 (no story mission index)
        PlayingScreen(float pX, float pY, float dX, float dY, int fare, float time)
            : selectedMission(-1), isCustom(true),
              cPickupX(pX), cPickupY(pY), cDestX(dX), cDestY(dY), cFare(fare), cTime(time) {}
        // Special ride: no story mission index either
        explicit PlayingScreen(SpecialRide ride) : selectedMission(-1), special(ride) {}
        std::optional<SpecialRide> getSpecial() const { return special; }
        int getSelectedMission() const { return selectedMission; }
        bool isCustomMission() const { return isCustom; }
        float getCustomPickupX() const { return cPickupX; }
        float getCustomPickupY() const { return cPickupY; }
        float getCustomDestX() const { return cDestX; }
        float getCustomDestY() const { return cDestY; }
        int getCustomFare() const { return cFare; }
        float getCustomTime() const { return cTime; }
        Ui::Hotspots& panelButtons() { return spots; }
        // Was this button clicked by the event just handled?
        bool wasClicked(PanelButton button) const { return clicked == static_cast<int>(button); }
        ScreenState* handleInput(const sf::Event& event) override;
        // The game and its panels are drawn by main.cpp and Hud
        void render(sf::RenderTarget&) override {}
        sf::Vector2f neededSize(sf::Vector2u) const override { return {}; }
        const char* name() const override { return "Mission"; }
        // The view the HUD or the panel on top was last drawn in
        void setPanelView(const sf::View& view) { panelView = view; }
        const sf::View& getPanelView() const { return panelView; }
    };

    // Mission builder: pick a pickup point and a destination on the campus map
    class CustomMissionScreen : public ScreenState {
    private:
        enum Button { Map, FareDown, FareUp, TimeDown, TimeUp, Start, Reset, Back };

        float cursorX = 1000, cursorY = 750;
        float pickupX = 0, pickupY = 0;
        float destX = 0, destY = 0;
        bool pickupSet = false;
        bool destSet = false;
        int fare = 100;
        float timeLimit = 60.0f;
        float animTimer = 0.0f;
        sf::FloatRect mapArea;        // the map as last drawn
        std::string warning;
        float warningTimer = 0.0f;

        void setPoint();              // at the crosshair: pickup first, then destination
        void resetPoints();
        void changeFare(int amount);
        void changeTime(float amount);
        void warn(const std::string& text);
        ScreenState* startRide();
        void drawMap(sf::RenderTarget& target);
    public:
        ScreenState* handleInput(const sf::Event& event) override;
        void render(sf::RenderTarget& target) override;
        const char* name() const override { return "Builder"; }
        sf::Vector2f neededSize(sf::Vector2u window) const override;
    };

    class UpgradeScreen : public ScreenState {
    private:
        // 1-4 are the upgrades and 5-9 the paint colours, like their keys
        enum Button { FirstPaint = 5, BuyPaint = 10, Back };
        float animTimer = 0.0f;
        std::string statusMsg;
        bool refused = false;         // statusMsg says why something could not be bought
        float statusTimer = 0.0f;
        int selected = 0; // highlighted option, 0 = none

        static constexpr int PaintPrice = 150;
        static int price(const UserProfile& user, int option);    // next level of upgrade 1-4, or -1
        static const char* upgradeName(int option);
        static const char* paintName(int index);
        void purchase(int option);
        void drawShowroom(sf::RenderTarget& target, sf::Vector2f pos, sf::Vector2f size);
        void drawUpgrade(sf::RenderTarget& target, int option, sf::Vector2f pos, sf::Vector2f size);
    public:
        ScreenState* handleInput(const sf::Event& event) override;
        void render(sf::RenderTarget& target) override;
        const char* name() const override { return "Garage"; }
        sf::Vector2f neededSize(sf::Vector2u window) const override;
    };
}

#endif
