#include "../include/Auth.h"
#include "../include/Campus.h"
#include "../include/SoundManager.h"
#include "../include/PasswordHash.h"
#include "../include/SafeFile.h"
#include "../include/Ui.h"
#include <cmath>
#include <bits/stdc++.h>
#include <cstdint>
using namespace std;
namespace KUET {

    using namespace Ui;

    // ===================== UserProfile Implementations =====================

    UserProfile::UserProfile()
        : totalEarnings(0), unlockedMission(1), highestScore(0),
          speedUpgrade(0), fuelUpgrade(0), armorUpgrade(0), turboUpgrade(0), paintIndex(0) {}
    UserProfile::UserProfile(string u, string h, int e, int m, int s, int spd, int f, int ar, int tb, int pnt)
        : username(u), passwordHash(h), totalEarnings(e), unlockedMission(m), highestScore(s),
          speedUpgrade(spd), fuelUpgrade(f), armorUpgrade(ar), turboUpgrade(tb), paintIndex(pnt) {}

    string UserProfile::getUsername() const { return username; }
    string UserProfile::getPasswordHash() const { return passwordHash; }
    void UserProfile::setPasswordHash(const string& h) { passwordHash = h; }
    int UserProfile::getTotalEarnings() const { return totalEarnings; }
    int UserProfile::getUnlockedMission() const { return unlockedMission; }
    int UserProfile::getHighestScore() const { return highestScore; }

    int UserProfile::getSpeedUpgrade() const { return speedUpgrade; }
    int UserProfile::getFuelUpgrade() const { return fuelUpgrade; }
    int UserProfile::getArmorUpgrade() const { return armorUpgrade; }
    int UserProfile::getTurboUpgrade() const { return turboUpgrade; }
    int UserProfile::getPaintIndex() const { return paintIndex; }

    void UserProfile::addEarnings(int amount) { if (amount > 0) totalEarnings += amount; }
    void UserProfile::spendEarnings(int amount) {
        if (amount > 0) totalEarnings -= amount;
        if (totalEarnings < 0) totalEarnings = 0;
    }
    void UserProfile::updateUnlockedMission(int m) { if (m > unlockedMission) unlockedMission = m; }
    void UserProfile::updateHighestScore(int score) { if (score > highestScore) highestScore = score; }

    void UserProfile::setSpeedUpgrade(int v) { speedUpgrade = v < 0 ? 0 : (v > 3 ? 3 : v); }
    void UserProfile::setFuelUpgrade(int v) { fuelUpgrade = v < 0 ? 0 : (v > 3 ? 3 : v); }
    void UserProfile::setArmorUpgrade(int v) { armorUpgrade = v < 0 ? 0 : (v > 3 ? 3 : v); }
    void UserProfile::setTurboUpgrade(int v) { turboUpgrade = v ? 1 : 0; }
    void UserProfile::setPaintIndex(int v) { paintIndex = v < 0 ? 0 : (v > 4 ? 4 : v); }

    // ===================== Account file helpers =====================
    //
    // users.txt holds one account per line, fields separated by spaces:
    //   username secret earnings unlockedMission score speed fuel armor turbo paint
    // "secret" is an Argon2id hash string; accounts created before hashing still
    // hold the old bitset encoding until their next successful login.

    namespace {
        struct UserRecord {
            string username, secret;
            int e = 0, m = 1, s = 0;
            int spd = 0, fuel = 0, ar = 0, tb = 0, pnt = 0;
        };

        // Parses one line; returns false for lines without username + secret.
        bool parseRecord(const string& line, UserRecord& r) {
            istringstream iss(line);
            if (!(iss >> r.username >> r.secret)) return false;
            iss >> r.e >> r.m >> r.s;
            // Extended upgrade fields (backward compatible: default 0 if absent)
            iss >> r.spd >> r.fuel >> r.ar >> r.tb >> r.pnt;
            return true;
        }

        string formatRecord(const UserProfile& u) {
            ostringstream os;
            os << u.getUsername() << " " << u.getPasswordHash()
               << " " << u.getTotalEarnings() << " " << u.getUnlockedMission()
               << " " << u.getHighestScore()
               << " " << u.getSpeedUpgrade() << " " << u.getFuelUpgrade()
               << " " << u.getArmorUpgrade() << " " << u.getTurboUpgrade()
               << " " << u.getPaintIndex();
            return os.str();
        }

        string firstToken(const string& line) {
            istringstream iss(line);
            string t;
            iss >> t;
            return t;
        }

        string joinLines(const vector<string>& lines) {
            string out;
            for (const auto& l : lines) { out += l; out += '\n'; }
            return out;
        }
    }

    // ===================== AuthManager Implementations =====================

    UserProfile AuthManager::currentUser;
    bool AuthManager::isLoggedIn = false;
    string AuthManager::usersFile = "users.txt";

    bool AuthManager::checkIsLoggedIn() { return isLoggedIn; }
    UserProfile& AuthManager::getCurrentUser() { return currentUser; }

    void AuthManager::setUsersFile(const string& path) { usersFile = path; }
    const string& AuthManager::getUsersFile() { return usersFile; }

    void AuthManager::logout() {
        isLoggedIn = false;
        currentUser = UserProfile();
    }

    bool AuthManager::isValidNewUsername(const string& username) {
        if (username.size() < 3 || username.size() > 20) return false;
        for (char c : username) {
            bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '-';
            if (!ok) return false;
        }
        return true;
    }

    bool AuthManager::userExists(const string& username) {
        vector<string> lines;
        SafeFile::readLines(usersFile, lines);
        for (const auto& line : lines)
            if (firstToken(line) == username) return true;
        return false;
    }

    bool AuthManager::loginUser(const string& username, const string& password) {
        if (!Password::init()) {
            cerr << "[AUTH] Password library failed to initialise\n";
            return false;
        }
        vector<string> lines;
        if (SafeFile::readLines(usersFile, lines) == SafeFile::ReadResult::Error) {
            cerr << "[AUTH] Could not read " << usersFile << "\n";
            return false;
        }
        for (const auto& line : lines) {
            UserRecord r;
            if (!parseRecord(line, r) || r.username != username) continue;
            if (!Password::verify(r.secret, password)) continue;

            currentUser = UserProfile(r.username, r.secret, r.e, r.m, r.s, r.spd, r.fuel, r.ar, r.tb, r.pnt);
            isLoggedIn = true;

            // Upgrade legacy (or outdated) records to a fresh Argon2id hash.
            if (Password::needsRehash(r.secret)) {
                string fresh = Password::hash(password);
                if (!fresh.empty()) {
                    currentUser.setPasswordHash(fresh);
                    if (saveProgress(0, currentUser.getUnlockedMission(), currentUser.getHighestScore()))
                        cout << "[AUTH] Account security upgraded for " << username << "\n";
                    else
                        cerr << "[AUTH] Could not save upgraded password hash; will retry next save\n";
                }
            }
            return true;
        }
        return false;
    }

    bool AuthManager::registerUser(const string& username, const string& password) {
        if (!isValidNewUsername(username) || password.empty()) return false;

        vector<string> lines;
        if (SafeFile::readLines(usersFile, lines) == SafeFile::ReadResult::Error) {
            cerr << "[AUTH] Could not read " << usersFile << "; account not created\n";
            return false;
        }
        for (const auto& line : lines)
            if (firstToken(line) == username) return false;

        string h = Password::hash(password);
        if (h.empty()) {
            cerr << "[AUTH] Could not hash password; account not created\n";
            return false;
        }
        lines.push_back(formatRecord(UserProfile(username, h)));
        if (!SafeFile::writeAtomically(usersFile, joinLines(lines))) {
            cerr << "[AUTH] Could not write " << usersFile << "; account not created\n";
            return false;
        }
        return true;
    }

    bool AuthManager::saveProgress(int extraEarnings, int highestMissionCompleted, int currentScore) {
        if (!isLoggedIn) return false;
        currentUser.addEarnings(extraEarnings);
        currentUser.updateUnlockedMission(highestMissionCompleted);
        currentUser.updateHighestScore(currentScore);

        // If the file exists but cannot be read, do NOT rewrite it: writing
        // what little we know would erase every other account.
        vector<string> lines;
        if (SafeFile::readLines(usersFile, lines) == SafeFile::ReadResult::Error) {
            cerr << "[SAVE] Could not read " << usersFile << "; progress not saved this time\n";
            return false;
        }

        // Other players' lines are copied through untouched, so their
        // password hashes are never decoded or rewritten.
        const string mine = formatRecord(currentUser);
        bool found = false;
        for (auto& line : lines) {
            if (firstToken(line) == currentUser.getUsername()) { line = mine; found = true; }
        }
        if (!found) lines.push_back(mine);  // e.g. users.txt was deleted while playing

        if (!SafeFile::writeAtomically(usersFile, joinLines(lines))) {
            cerr << "[SAVE] Could not write " << usersFile << "; previous save kept\n";
            return false;
        }
        return true;
    }

    // Persist current upgrades after a purchase in the garage
    bool AuthManager::saveUpgrades() {
        if (!isLoggedIn) return false;
        return saveProgress(0, currentUser.getUnlockedMission(), currentUser.getHighestScore());
    }

    namespace {
        // 0-9 for a number key, above the letters or on the number pad; else -1
        int digitOf(sf::Keyboard::Key key) {
            using Key = sf::Keyboard::Key;
            if (key >= Key::Num0 && key <= Key::Num9) return (int)key - (int)Key::Num0;
            if (key >= Key::Numpad0 && key <= Key::Numpad9) return (int)key - (int)Key::Numpad0;
            return -1;
        }

        void drawBackButton(sf::RenderWindow& window, Hotspots& spots, int id, const sf::Font& font) {
            spots.add(id, sf::FloatRect(sf::Vector2f(0.f, 0.f), sf::Vector2f(170.f, 100.f)));
            button(window, spots, id, sf::Vector2f(20.f, 22.f), sf::Vector2f(130.f, 60.f), "<  BACK", font,
                   sf::Color(44, 58, 92));
        }

        const sf::Color ButtonOff(60, 66, 82);   // a button that can't do anything yet
    }

    // ===================== LOGIN SCREEN =====================

    string& LoginScreen::currentText() {
        return field == Field::Username ? uname : field == Field::Password ? pass : again;
    }

    void LoginScreen::nextField(bool backwards) {
        const int count = form == Form::Register ? 3 : 2;
        field = static_cast<Field>(((int)field + (backwards ? count - 1 : 1)) % count);
    }

    // What has been typed is kept, so a new player who started on the wrong
    // form doesn't have to type it again.
    void LoginScreen::switchTo(Form target) {
        form = target;
        message.clear();
        offerSwitch = false;
        std::fill(again.begin(), again.end(), '\0');
        again.clear();
        field = uname.empty() ? Field::Username
              : form == Form::Register && !pass.empty() ? Field::Again : Field::Password;
    }

    void LoginScreen::fail(const string& why, bool canSwitch) {
        SoundManager::play(SFX::Error);
        status = Status::Idle;
        message = why;
        offerSwitch = canSwitch;
    }

    // Checks the form, then leaves the slow part to update()
    void LoginScreen::submit() {
        if (uname.empty()) { field = Field::Username; return fail("Please enter a username."); }
        if (pass.empty()) { field = Field::Password; return fail("Please enter a password."); }
        if (form == Form::LogIn) {
            if (!AuthManager::userExists(uname))
                return fail("There is no account named \"" + uname + "\".", true);
        } else {
            if (AuthManager::userExists(uname))
                return fail("\"" + uname + "\" is already registered.", true);
            if (!AuthManager::isValidNewUsername(uname)) {
                field = Field::Username;
                return fail("Username: 3-20 letters, digits, _ . or - (no spaces).");
            }
            if (again.empty()) { field = Field::Again; return fail("Please type the password again."); }
            if (again != pass) { field = Field::Again; return fail("The two passwords are different."); }
        }
        SoundManager::play(SFX::Click);
        message.clear();
        offerSwitch = false;
        status = Status::Working;
        framesWaited = 0;
    }

    void LoginScreen::finish() {
        const bool registering = form == Form::Register;
        if (registering && !AuthManager::registerUser(uname, pass))
            return fail("The account could not be created. Please try again.");
        if (!AuthManager::loginUser(uname, pass)) {
            field = Field::Password;
            return fail("Wrong password. Please try again.");
        }
        SoundManager::play(SFX::Success);
        for (string* secret : {&pass, &again}) {   // don't keep the password around
            std::fill(secret->begin(), secret->end(), '\0');
            secret->clear();
        }
        status = Status::Done;
        doneTimer = 0.8f;
    }

    ScreenState* LoginScreen::update(float dt) {
        if (status == Status::Working) {
            // Hashing the password stops the game for a moment, so let the
            // "Logging in..." label reach the screen first
            if (++framesWaited > 2) finish();
        } else if (status == Status::Done) {
            doneTimer -= dt;
            if (doneTimer <= 0.f) return new DashboardScreen(form == Form::Register);
        }
        return this;
    }

    ScreenState* LoginScreen::handleInput(const sf::Event& event) {
        const int clicked = spots.handle(event);
        if (status != Status::Idle) return this;   // busy: the form can't be changed now

        if (clicked != Ui::Hotspots::None) {
            if (clicked != Submit) SoundManager::play(SFX::Click);
            switch (clicked) {
                case LogInTab:     if (form != Form::LogIn) switchTo(Form::LogIn); break;
                case RegisterTab:  if (form != Form::Register) switchTo(Form::Register); break;
                case UsernameBox:  field = Field::Username; break;
                case PasswordBox:  field = Field::Password; break;
                case AgainBox:     field = Field::Again; break;
                case ShowPassword: showPassword = !showPassword; break;
                case SwitchForm:   switchTo(form == Form::LogIn ? Form::Register : Form::LogIn); break;
                case Submit:       submit(); break;
            }
            return this;
        }

        if (const auto* te = event.getIf<sf::Event::TextEntered>()) {
            string& text = currentText();
            const bool typed = te->unicode >= 32 && te->unicode < 127;
            if (typed) text += static_cast<char>(te->unicode);
            else if (te->unicode == '\b' && !text.empty()) text.pop_back();
            if (typed || te->unicode == '\b') {
                message.clear();       // any edit cancels an offer to switch forms
                offerSwitch = false;
                SoundManager::play(SFX::Click);
            }
        }

        if (const auto* kp = event.getIf<sf::Event::KeyPressed>()) {
            if (kp->code == sf::Keyboard::Key::Tab) {
                SoundManager::play(SFX::Click);
                nextField(kp->shift);
            } else if (kp->code == sf::Keyboard::Key::Left || kp->code == sf::Keyboard::Key::Right) {
                const Form target = kp->code == sf::Keyboard::Key::Left ? Form::LogIn : Form::Register;
                if (target != form) {
                    SoundManager::play(SFX::Click);
                    switchTo(target);
                }
            } else if (kp->code == sf::Keyboard::Key::Enter) {
                const string& next = field == Field::Username ? pass : again;
                const bool lastField = field == Field::Again || (field == Field::Password && form == Form::LogIn);
                if (offerSwitch) {
                    SoundManager::play(SFX::Click);
                    switchTo(form == Form::LogIn ? Form::Register : Form::LogIn);
                } else if (!lastField && !currentText().empty() && next.empty()) {
                    SoundManager::play(SFX::Click);
                    nextField(false);
                } else {
                    submit();
                }
            }
        }
        return this;
    }

    void LoginScreen::render(sf::RenderWindow& window, const sf::Font& font) {
        animTimer += 1.f / 60.f;
        cursorTimer += 1.f / 60.f;

        const sf::Vector2f ws = window.getView().getSize();
        const float cx = std::round(ws.x / 2.f), top = std::round(ws.y / 2.f) - 280.f;
        const float left = cx - 200.f, width = 400.f;
        const bool registering = form == Form::Register;
        const bool busy = status != Status::Idle;
        spots.clear();

        drawBackground(window, 0.f);
        drawAnimatedNeonBackground(window, animTimer, true);

        // Center neon panel
        drawNeonPanel(window, sf::Vector2f(cx - 270.f, top), sf::Vector2f(540.f, 560.f), UIPalette::NeonCyan);

        // Title with neon glow
        sf::Text title(font, "KUET RICKSHAW RUSH", 36);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(UIPalette::TextMain);
        float glowPulse = 0.6f + 0.4f * std::sin(animTimer * 2.5f);
        title.setOutlineThickness(2.f);
        title.setOutlineColor(sf::Color(
            (std::uint8_t)(UIPalette::NeonPink.r),
            (std::uint8_t)(UIPalette::NeonPink.g * 0.5f + glowPulse * 100.f),
            (std::uint8_t)(UIPalette::NeonPink.b)));
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin(sf::Vector2f(tb.position.x + tb.size.x / 2.f, tb.position.y + tb.size.y / 2.f));
        title.setPosition(sf::Vector2f(cx, top + 34.f));
        window.draw(title);

        drawCentered(window, font, "DRIVER PORTAL  //  NEON ACCESS", 13, UIPalette::NeonCyan2, cx, top + 68.f);

        // LOG IN | REGISTER
        struct Tab { Button id; const char* label; bool active; };
        const Tab tabs[2] = {{LogInTab, "LOG IN", !registering}, {RegisterTab, "REGISTER", registering}};
        for (int i = 0; i < 2; ++i) {
            const sf::FloatRect area(sf::Vector2f(left + i * width / 2.f, top + 90.f), sf::Vector2f(width / 2.f, 42.f));
            spots.add(tabs[i].id, area);
            const bool hover = !busy && spots.contains(area);
            sf::RectangleShape body(area.size);
            body.setPosition(area.position);
            const sf::Color pink = UIPalette::NeonPink;
            body.setFillColor(sf::Color(pink.r, pink.g, pink.b, tabs[i].active ? 55 : hover ? 28 : 0));
            window.draw(body);
            sf::RectangleShape line(sf::Vector2f(area.size.x, tabs[i].active ? 3.f : 1.f));
            line.setPosition(sf::Vector2f(area.position.x, area.position.y + area.size.y));
            line.setFillColor(tabs[i].active ? pink : sf::Color(90, 110, 150));
            window.draw(line);
            drawCentered(window, font, tabs[i].label, 15,
                         tabs[i].active || hover ? sf::Color::White : sf::Color(160, 175, 205),
                         area.position.x + area.size.x / 2.f, area.position.y + area.size.y / 2.f, true);
        }

        // Input boxes
        const bool cursorVisible = !busy && (int)(cursorTimer * 2) % 2 == 0;
        auto input = [&](Button id, Field which, const char* label, const string& value, float y, bool secret) {
            const sf::Vector2f pos(left, y), size(width, 46.f);
            const bool focused = field == which;
            spots.add(id, sf::FloatRect(pos - sf::Vector2f(0.f, 22.f), size + sf::Vector2f(0.f, 22.f)));
            drawNeonInput(window, pos, size, focused, label, font);
            const bool toggle = which == Field::Password;
            sf::Text text(font, secret && !showPassword ? string(value.size(), '*') : value, 20);
            // Long text: show the end, where the player is typing
            while (text.getLocalBounds().size.x > width - (toggle ? 90.f : 36.f)) {
                sf::String shorter = text.getString();
                shorter.erase(0);
                text.setString(shorter);
            }
            if (focused && cursorVisible) text.setString(text.getString() + "|");
            text.setFillColor(sf::Color::White);
            text.setPosition(sf::Vector2f(pos.x + 14.f, pos.y + 10.f));
            window.draw(text);
            if (toggle) {
                const sf::FloatRect area(sf::Vector2f(left + width - 64.f, y), sf::Vector2f(64.f, size.y));
                spots.add(ShowPassword, area);
                drawCentered(window, font, showPassword ? "HIDE" : "SHOW", 12,
                             !busy && spots.contains(area) ? sf::Color::White : UIPalette::NeonCyan2,
                             left + width - 32.f, y + size.y / 2.f, true);
            }
        };

        float buttonY;
        if (registering) {
            input(UsernameBox, Field::Username, "USERNAME", uname, top + 168.f, false);
            input(PasswordBox, Field::Password, "PASSWORD", pass, top + 263.f, true);
            input(AgainBox, Field::Again, "PASSWORD AGAIN", again, top + 338.f, true);
            sf::Text rule(font, "3-20 letters, digits, _ . or -", 12);
            rule.setFillColor(UIPalette::TextSub);
            rule.setPosition(sf::Vector2f(left, top + 218.f));
            window.draw(rule);
            buttonY = top + 399.f;
        } else {
            input(UsernameBox, Field::Username, "USERNAME", uname, top + 178.f, false);
            input(PasswordBox, Field::Password, "PASSWORD", pass, top + 264.f, true);
            drawCentered(window, font, "TAB: next field     LEFT / RIGHT: Log in or Register", 11,
                         UIPalette::TextSub, cx, top + 326.f);
            buttonY = top + 350.f;
        }

        const char* action = registering ? "CREATE ACCOUNT" : "LOG IN";
        const sf::Vector2f buttonPos(left, buttonY), buttonSize(width, 50.f);
        if (busy) drawNeonButton(window, buttonPos, buttonSize, action, font, sf::Color(90, 60, 85));
        else button(window, spots, Submit, buttonPos, buttonSize, action, font, UIPalette::NeonPink, animTimer);

        // What went wrong, then a link to the other form
        if (!message.empty())
            drawCentered(window, font, message, 14, sf::Color(255, 120, 160), cx, buttonY + 68.f);
        if (!busy) {
            const string link = offerSwitch ? (registering ? "Log in to it  [ ENTER ]" : "Register it  [ ENTER ]")
                                            : (registering ? "Have an account? Log in" : "New driver? Register");
            const sf::FloatRect area(sf::Vector2f(cx - 120.f, buttonY + 78.f), sf::Vector2f(240.f, 26.f));
            spots.add(SwitchForm, area);
            drawCentered(window, font, link, 14, spots.contains(area) ? sf::Color::White : UIPalette::NeonCyan2,
                         cx, buttonY + 91.f, true);
        }

        // Where the player stands
        const char* label = status == Status::Idle ? "Not logged in"
                          : status == Status::Working ? (registering ? "Signing up..." : "Logging in...")
                                                      : (registering ? "Signed up" : "Logged in");
        const sf::Color color = status == Status::Idle ? UIPalette::TextSub
                              : status == Status::Working ? sf::Color(255, 190, 110) : sf::Color(95, 233, 168);
        drawStatusPill(window, font, label, color, cx, top + 506.f, true);

        drawCentered(window, font, "KUET CAMPUS EDITION  v3.0  //  NEON", 11, UIPalette::TextSub, cx, top + 546.f);
    }

    // ===================== DASHBOARD SCREEN =====================

    ScreenState* DashboardScreen::handleInput(const sf::Event& event) {
        int chosen = spots.handle(event);
        if (const auto* kp = event.getIf<sf::Event::KeyPressed>()) {
            const int digit = digitOf(kp->code);
            if (digit >= 1 && digit <= 5) chosen = Mission1 + digit - 1;
            else if (kp->code == sf::Keyboard::Key::U || kp->code == sf::Keyboard::Key::G) chosen = Garage;
            else if (kp->code == sf::Keyboard::Key::C) chosen = CustomRide;
        }
        if (chosen == Ui::Hotspots::None) return this;

        if (chosen <= Mission5) {
            const int mission = chosen - Mission1;
            if (mission >= AuthManager::getCurrentUser().getUnlockedMission()) {
                SoundManager::play(SFX::Error);
                lockedChosen = mission + 1;
                noticeTimer = 3.0f;
                return this;
            }
            SoundManager::play(SFX::Click);
            return new PlayingScreen(mission);
        }
        SoundManager::play(SFX::Click);
        if (chosen == Garage) return new UpgradeScreen();
        if (chosen == CustomRide) return new CustomMissionScreen();
        AuthManager::logout();
        return new LoginScreen();
    }

    void DashboardScreen::render(sf::RenderWindow& window, const sf::Font& font) {
        animTimer += 1.f / 60.f;
        if (noticeTimer > 0.f) noticeTimer -= 1.f / 60.f;
        const sf::Vector2f ws = window.getView().getSize();
        const float cx = std::round(ws.x / 2.f);

        drawBackground(window, 0.f);
        drawAnimatedNeonBackground(window, animTimer, true);
        spots.clear();

        // Who is logged in, and the way out
        const std::string unameStr = AuthManager::getCurrentUser().getUsername();
        const sf::FloatRect pill = drawStatusPill(window, font, "Logged in: " + unameStr,
                                                  sf::Color(95, 233, 168), 18.f, 16.f, false);
        const sf::FloatRect out(sf::Vector2f(pill.position.x + pill.size.x + 10.f, 16.f), sf::Vector2f(92.f, 28.f));
        // Easy to hit with a finger: the space around the button counts too
        spots.add(LogOut, sf::FloatRect(sf::Vector2f(out.position.x - 5.f, 0.f), sf::Vector2f(out.size.x + 20.f, 58.f)));
        sf::RectangleShape outBox(out.size);
        outBox.setPosition(out.position);
        outBox.setFillColor(sf::Color(10, 16, 28, 215));
        outBox.setOutlineThickness(1.5f);
        outBox.setOutlineColor(spots.contains(out) ? sf::Color::White : sf::Color(90, 110, 150));
        window.draw(outBox);
        drawCentered(window, font, "LOG OUT", 13, spots.contains(out) ? sf::Color::White : UIPalette::TextSub,
                     out.position.x + out.size.x / 2.f, out.position.y + out.size.y / 2.f, true);

        // Header neon panel
        const float top = 60.f;
        drawNeonPanel(window, sf::Vector2f(cx - 440.f, top), sf::Vector2f(880.f, 120.f), UIPalette::NeonGold);

        sf::Text title(font, "DRIVER DASHBOARD", 34);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(UIPalette::TextMain);
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin(sf::Vector2f(tb.position.x + tb.size.x / 2.f, 0));
        title.setPosition(sf::Vector2f(cx, top + 15.f));
        window.draw(title);

        sf::Text welc(font, (newAccount ? "WELCOME, " : "WELCOME BACK, ") + unameStr, 18);
        welc.setFillColor(UIPalette::NeonGold);
        welc.setStyle(sf::Text::Bold);
        sf::FloatRect wb = welc.getLocalBounds();
        welc.setOrigin(sf::Vector2f(wb.position.x + wb.size.x / 2.f, 0));
        welc.setPosition(sf::Vector2f(cx, top + 82.f));
        window.draw(welc);

        int earnings = AuthManager::getCurrentUser().getTotalEarnings();
        int unlocked = AuthManager::getCurrentUser().getUnlockedMission();
        int highScore = AuthManager::getCurrentUser().getHighestScore();

        // Stat cards row
        const float cardW = 270.f, cardH = 150.f, gap = 24.f;
        float startX = cx - (cardW * 3 + gap * 2) / 2.f;
        float cardY = top + 155.f;

        struct StatCard { std::string label; std::string value; std::string unit; sf::Color color; };
        StatCard cards[3] = {
            {"TOTAL BALANCE", to_string(earnings), "TK", UIPalette::NeonGold},
            {"MISSIONS UNLOCKED", to_string(std::min(unlocked, 5)) + " / 5", "", UIPalette::NeonCyan2},
            {"HIGHEST SCORE", to_string(highScore), "XP", UIPalette::NeonPink2}
        };

        for (int i = 0; i < 3; ++i) {
            float x = startX + i * (cardW + gap);
            drawNeonCard(window, sf::Vector2f(x, cardY), sf::Vector2f(cardW, cardH), cards[i].color);

            sf::Text clbl(font, cards[i].label, 13);
            clbl.setFillColor(UIPalette::TextSub);
            sf::FloatRect clb = clbl.getLocalBounds();
            clbl.setOrigin(sf::Vector2f(clb.position.x + clb.size.x / 2.f, 0));
            clbl.setPosition(sf::Vector2f(x + cardW / 2.f, cardY + 22.f));
            window.draw(clbl);

            sf::Text cval(font, cards[i].value, 34);
            cval.setStyle(sf::Text::Bold);
            cval.setFillColor(cards[i].color);
            sf::FloatRect cvb = cval.getLocalBounds();
            cval.setOrigin(sf::Vector2f(cvb.position.x + cvb.size.x / 2.f, 0));
            cval.setPosition(sf::Vector2f(x + cardW / 2.f, cardY + 62.f));
            window.draw(cval);

            if (!cards[i].unit.empty()) {
                sf::Text cunit(font, cards[i].unit, 15);
                cunit.setFillColor(sf::Color(200, 210, 230));
                sf::FloatRect cub = cunit.getLocalBounds();
                cunit.setOrigin(sf::Vector2f(cub.position.x + cub.size.x / 2.f, 0));
                cunit.setPosition(sf::Vector2f(x + cardW / 2.f, cardY + 108.f));
                window.draw(cunit);
            }
        }

        // Mission select panel
        float mY = cardY + cardH + 30.f;
        drawNeonPanel(window, sf::Vector2f(cx - 440.f, mY), sf::Vector2f(880.f, 240.f), UIPalette::NeonCyan);

        sf::Text mh(font, "SELECT MISSION", 24);
        mh.setStyle(sf::Text::Bold);
        mh.setFillColor(UIPalette::NeonCyan2);
        sf::FloatRect mhb = mh.getLocalBounds();
        mh.setOrigin(sf::Vector2f(mhb.position.x + mhb.size.x / 2.f, 0));
        mh.setPosition(sf::Vector2f(cx, mY + 18.f));
        window.draw(mh);

        struct MissionInfo { std::string from, to, fare; };
        const MissionInfo missions[5] = {
            {"Main Gate ->", "CSE Building", "Fare: 50 TK"},
            {"CSE Building ->", "KUET Library", "Fare: 75 TK"},
            {"KUET Library ->", "Shaheed Minar", "Fare: 60 TK"},
            {"Shaheed Minar ->", "Amar Ekushey Hall", "Fare: 80 TK"},
            {"Amar Ekushey Hall ->", "Main Gate", "Fare: 150 TK"}
        };

        const float btnW = 160.f, btnH = 52.f, btnGap = 14.f;
        float bStartX = cx - (btnW * 5 + btnGap * 4) / 2.f;

        for (int i = 0; i < 5; ++i) {
            float x = bStartX + i * (btnW + btnGap);
            bool locked = (i >= unlocked);
            // Gradient of neon colors for unlocked buttons
            static const sf::Color grad[5] = {
                sf::Color(0, 184, 204), UIPalette::NeonCyan, UIPalette::NeonGold,
                UIPalette::NeonPink, UIPalette::NeonPink2
            };

            // The route under the button belongs to it: clicking there works too
            const sf::FloatRect area(sf::Vector2f(x, mY + 60.f), sf::Vector2f(btnW, 130.f));
            spots.add(Mission1 + i, area);
            const bool hover = spots.contains(area);
            drawNeonButton(window, area.position, sf::Vector2f(btnW, btnH), "MISSION " + to_string(i + 1), font,
                           locked ? sf::Color(60, 66, 82) : grad[i], animTimer,
                           hover && !locked, hover && spots.isPressed(Mission1 + i));

            const sf::Color routeColor = locked ? sf::Color(120, 130, 150) : UIPalette::TextSub;
            const float mid = x + btnW / 2.f;
            drawCentered(window, font, missions[i].from, 12, routeColor, mid, mY + 129.f);
            drawCentered(window, font, missions[i].to, 12, routeColor, mid, mY + 145.f);
            drawCentered(window, font, missions[i].fare, 12, UIPalette::NeonGold, mid, mY + 163.f);
            if (locked) drawCentered(window, font, "LOCKED", 11, sf::Color(255, 90, 120), mid, mY + 180.f, true);
        }

        if (noticeTimer > 0.f)
            drawCentered(window, font, "Mission " + to_string(lockedChosen) + " is locked. Finish mission "
                                       + to_string(unlocked) + " first.",
                         15, sf::Color(255, 120, 160), cx, mY + 214.f);
        else
            drawCentered(window, font, "Click a mission to start, or press 1-5", 15, UIPalette::TextSub, cx, mY + 214.f);

        // Garage (upgrade shop) and mission builder
        const float gBtnY = mY + 260.f;
        const sf::Vector2f bigButton(420.f, 58.f);
        button(window, spots, Garage, sf::Vector2f(cx - 440.f, gBtnY), bigButton,
               "GARAGE / UPGRADES   [ U ]", font, UIPalette::NeonPink, animTimer);
        drawCentered(window, font, "Buy speed, fuel tank, armor, turbo & paint with your TK", 12,
                     UIPalette::NeonCyan2, cx - 230.f, gBtnY + 76.f);
        button(window, spots, CustomRide, sf::Vector2f(cx + 20.f, gBtnY), bigButton,
               "CUSTOM RIDE   [ C ]", font, UIPalette::NeonCyan, animTimer);
        drawCentered(window, font, "Practice on your own route (no TK is added)", 12,
                     UIPalette::NeonCyan2, cx + 230.f, gBtnY + 76.f);
    }

    // ===================== PLAYING SCREEN =====================

    ScreenState* PlayingScreen::handleInput(const sf::Event& event) {
        clicked = spots.handle(event);
        return this;
    }

    void PlayingScreen::render(sf::RenderWindow& /*window*/, const sf::Font& /*font*/) {
        // In-game map rendering happens in main.cpp via dynamic_cast.
        // This method exists to satisfy the interface.
    }

    // ===================== CUSTOM MISSION BUILDER =====================

    namespace {
        // Size of the campus map in the builder, and its scale
        const sf::Vector2f MapSize(1200.f, 850.f);
        const sf::Vector2f CampusSize(2000.f, 1500.f);
        const float MapScaleX = MapSize.x / CampusSize.x, MapScaleY = MapSize.y / CampusSize.y;

        // The closest point on the middle of a road
        sf::Vector2f snapToRoad(float x, float y) {
            float bestD2 = 1e18f;
            sf::Vector2f best(x, y);
            for (const auto& r : buildCampusRoads()) {
                sf::Vector2f t = r.isVertical
                    ? sf::Vector2f(r.x + r.width * 0.5f, std::max(r.y, std::min(y, r.y + r.height)))
                    : sf::Vector2f(std::max(r.x, std::min(x, r.x + r.width)), r.y + r.height * 0.5f);
                float dx = t.x - x, dy = t.y - y;
                float d2 = dx*dx + dy*dy;
                if (d2 < bestD2) { bestD2 = d2; best = t; }
            }
            return best;
        }
    }

    void CustomMissionScreen::warn(const string& text) {
        SoundManager::play(SFX::Error);
        warning = text;
        warningTimer = 3.0f;
    }

    void CustomMissionScreen::setPoint() {
        const sf::Vector2f p = snapToRoad(cursorX, cursorY);
        if (!pickupSet) {
            pickupX = p.x; pickupY = p.y;
            pickupSet = true;
        } else {
            // A ride ends within 100 units of its destination, so it has to be further away
            const float dx = p.x - pickupX, dy = p.y - pickupY;
            if (dx*dx + dy*dy < 150.f * 150.f) return warn("Too close to the pickup point.");
            destX = p.x; destY = p.y;
            destSet = true;
        }
        warningTimer = 0.f;
        SoundManager::play(SFX::Click);
    }

    void CustomMissionScreen::resetPoints() {
        SoundManager::play(SFX::Click);
        pickupSet = destSet = false;
        warningTimer = 0.f;
    }

    void CustomMissionScreen::changeFare(int amount) { fare = std::max(20, std::min(1000, fare + amount)); }

    void CustomMissionScreen::changeTime(float amount) {
        timeLimit = std::max(10.f, std::min(300.f, timeLimit + amount));
    }

    ScreenState* CustomMissionScreen::startRide() {
        if (!pickupSet || !destSet) {
            warn(pickupSet ? "Set the destination first." : "Set the pickup point first.");
            return this;
        }
        SoundManager::play(SFX::Click);
        return new PlayingScreen(pickupX, pickupY, destX, destY, fare, timeLimit);
    }

    ScreenState* CustomMissionScreen::handleInput(const sf::Event& event) {
        const int clicked = spots.handle(event);

        // The crosshair follows the mouse over the map
        const bool mouseEvent = event.is<sf::Event::MouseMoved>() || event.is<sf::Event::MouseButtonPressed>();
        if (clicked == Map || (mouseEvent && spots.hovered() == Map)) {
            const sf::Vector2f onMap = spots.mousePosition() - mapOrigin;
            cursorX = onMap.x / MapScaleX;
            cursorY = onMap.y / MapScaleY;
        }

        switch (clicked) {
            case Map:      setPoint(); return this;
            case Start:    return startRide();
            case Reset:    resetPoints(); return this;
            case FareDown: SoundManager::play(SFX::Click); changeFare(-20); return this;
            case FareUp:   SoundManager::play(SFX::Click); changeFare(20); return this;
            case TimeDown: SoundManager::play(SFX::Click); changeTime(-5.f); return this;
            case TimeUp:   SoundManager::play(SFX::Click); changeTime(5.f); return this;
            case Back:     SoundManager::play(SFX::Click); return new DashboardScreen();
        }

        if (const auto* kp = event.getIf<sf::Event::KeyPressed>()) {
            using Key = sf::Keyboard::Key;
            const float step = 15.0f;
            switch (kp->code) {
                // Move the crosshair
                case Key::W: case Key::Up:    cursorY -= step; break;
                case Key::S: case Key::Down:  cursorY += step; break;
                case Key::A: case Key::Left:  cursorX -= step; break;
                case Key::D: case Key::Right: cursorX += step; break;

                case Key::Space:     setPoint(); break;
                case Key::Backspace: resetPoints(); break;

                case Key::Equal: case Key::Add:       changeFare(20); break;
                case Key::Hyphen: case Key::Subtract: changeFare(-20); break;
                case Key::RBracket: changeTime(5.f); break;
                case Key::LBracket: changeTime(-5.f); break;

                case Key::Enter: return startRide();
                case Key::Escape: case Key::C:
                    SoundManager::play(SFX::Click);
                    return new DashboardScreen();
                default: break;
            }
            // Stay on the campus map
            cursorX = std::max(0.f, std::min(CampusSize.x, cursorX));
            cursorY = std::max(0.f, std::min(CampusSize.y, cursorY));
        }
        return this;
    }

    void CustomMissionScreen::render(sf::RenderWindow& window, const sf::Font& font) {
        animTimer += 1.f / 60.f;
        if (warningTimer > 0.f) warningTimer -= 1.f / 60.f;

        const sf::Vector2f ws = window.getView().getSize();
        const float cx = std::round(ws.x / 2.f);

        drawBackground(window, 0.f);
        drawAnimatedNeonBackground(window, animTimer, false);
        spots.clear();
        drawBackButton(window, spots, Back, font);

        // Header panel
        drawNeonPanel(window, sf::Vector2f(cx - 470.f, 15.f), sf::Vector2f(940.f, 70.f), UIPalette::NeonCyan);
        sf::Text title(font, "CUSTOM MISSION BUILDER", 28);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(UIPalette::TextMain);
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin(sf::Vector2f(tb.position.x + tb.size.x / 2.f, 0));
        title.setPosition(sf::Vector2f(cx, 28.f));
        window.draw(title);

        // Campus mini-map
        mapOrigin = sf::Vector2f(cx - 600.f, 105.f);
        spots.add(Map, sf::FloatRect(mapOrigin, MapSize));
        sf::RectangleShape mapBg(MapSize);
        mapBg.setFillColor(sf::Color(28, 34, 48, 240));
        mapBg.setOutlineThickness(2.f);
        mapBg.setOutlineColor(sf::Color(120, 140, 175));
        mapBg.setPosition(mapOrigin);
        window.draw(mapBg);

        const float scaleW = MapScaleX, scaleH = MapScaleY;
        auto toScreen = [&](float wx, float wy) {
            return mapOrigin + sf::Vector2f(wx * scaleW, wy * scaleH);
        };

        // Water / lake backdrop
        sf::RectangleShape water(MapSize);
        water.setPosition(mapOrigin);
        water.setFillColor(sf::Color(30, 60, 90, 90));
        window.draw(water);

        // Buildings (colored rectangles)
        auto cbd = buildCampusBuildings();
        for (const auto& b : cbd) {
            sf::Vector2f p = toScreen(b.x, b.y);
            sf::Vector2f s(b.width * scaleW, b.height * scaleH);
            sf::RectangleShape r(s);
            r.setFillColor(b.color);
            r.setPosition(p);
            window.draw(r);
        }

        // Roads (light gray bands with a center line)
        auto crd = buildCampusRoads();
        for (const auto& rd : crd) {
            sf::Vector2f p = toScreen(rd.x, rd.y);
            sf::Vector2f s(rd.width * scaleW, rd.height * scaleH);
            sf::RectangleShape r(s);
            r.setFillColor(sf::Color(150, 155, 165));
            r.setOutlineThickness(1.f);
            r.setOutlineColor(sf::Color(200, 205, 215));
            r.setPosition(p);
            window.draw(r);
        }

        // Crosshair
        sf::Vector2f ch = toScreen(cursorX, cursorY);
        sf::CircleShape ring(12.f);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(2.5f);
        ring.setOutlineColor(sf::Color(80, 240, 255));
        ring.setOrigin(sf::Vector2f(12.f, 12.f));
        ring.setPosition(ch);
        window.draw(ring);
        sf::CircleShape dot(3.f);
        dot.setFillColor(sf::Color(80, 240, 255));
        dot.setOrigin(sf::Vector2f(3.f, 3.f));
        dot.setPosition(ch);
        window.draw(dot);

        // Pickup marker
        if (pickupSet) {
            sf::Vector2f pp = toScreen(pickupX, pickupY);
            sf::CircleShape pm(11.f);
            pm.setFillColor(sf::Color(60, 220, 90, 200));
            pm.setOutlineThickness(2.f);
            pm.setOutlineColor(sf::Color::White);
            pm.setOrigin(sf::Vector2f(11.f, 11.f));
            pm.setPosition(pp);
            window.draw(pm);
            sf::Text pt(font, "PICKUP", 13);
            pt.setFillColor(sf::Color(60, 220, 90));
            pt.setOutlineThickness(2.f);
            pt.setOutlineColor(sf::Color::Black);
            pt.setPosition(pp + sf::Vector2f(16.f, -6.f));
            window.draw(pt);
        }

        // Destination marker
        if (destSet) {
            sf::Vector2f dp = toScreen(destX, destY);
            sf::CircleShape dm(11.f);
            dm.setFillColor(sf::Color(255, 200, 0, 200));
            dm.setOutlineThickness(2.f);
            dm.setOutlineColor(sf::Color::White);
            dm.setOrigin(sf::Vector2f(11.f, 11.f));
            dm.setPosition(dp);
            window.draw(dm);
            sf::Text dt(font, "DEST", 13);
            dt.setFillColor(sf::Color(255, 200, 0));
            dt.setOutlineThickness(2.f);
            dt.setOutlineColor(sf::Color::Black);
            dt.setPosition(dp + sf::Vector2f(16.f, -6.f));
            window.draw(dt);
        }

        // Right-hand control panel, with controls large enough for a phone
        const float panelX = cx + 620.f, panelW = 320.f, panelMid = panelX + panelW / 2.f;
        const float left = panelX + 20.f, inner = panelW - 40.f;
        drawNeonPanel(window, sf::Vector2f(panelX, 105.f), sf::Vector2f(panelW, 850.f), UIPalette::NeonGold);

        auto line = [&](const string& text, unsigned int size, sf::Color color, float y) {
            sf::Text t(font, text, size);
            t.setFillColor(color);
            t.setPosition(sf::Vector2f(left, y));
            window.draw(t);
        };
        const sf::Color plain(235, 240, 250);
        line("1.  Pick a PICKUP point", 21, pickupSet ? sf::Color(60, 220, 90) : plain, 130.f);
        line("2.  Pick a DESTINATION", 21, destSet ? sf::Color(255, 200, 0) : plain, 170.f);

        // What to do next, or what went wrong
        if (warningTimer > 0.f) line(warning, 18, sf::Color(255, 120, 160), 220.f);
        else line(!pickupSet ? "Click the map to set the pickup." :
                  !destSet   ? "Now click the destination." :
                               "Ready! Click again to move it.", 18, UIPalette::NeonCyan2, 220.f);

        // Fare and time with - and + buttons
        auto stepper = [&](Button down, Button up, const string& label, const string& value, sf::Color color, float y) {
            const sf::Color base(44, 58, 92);
            const sf::Vector2f size(64.f, 64.f);
            button(window, spots, down, sf::Vector2f(left, y), size, "-", font, base);
            button(window, spots, up, sf::Vector2f(left + inner - size.x, y), size, "+", font, base);
            drawCentered(window, font, label, 14, UIPalette::TextSub, panelMid, y + 14.f);
            drawCentered(window, font, value, 24, color, panelMid, y + 42.f, true);
        };
        stepper(FareDown, FareUp, "FARE", std::to_string(fare) + " TK", UIPalette::NeonPink, 274.f);
        stepper(TimeDown, TimeUp, "TIME LIMIT", std::to_string((int)timeLimit) + " s", UIPalette::NeonCyan2, 360.f);

        const bool ready = pickupSet && destSet;
        button(window, spots, Start, sf::Vector2f(left, 458.f), sf::Vector2f(inner, 84.f), "START RIDE",
               font, ready ? UIPalette::NeonPink : ButtonOff, ready ? animTimer : 0.f);
        button(window, spots, Reset, sf::Vector2f(left, 564.f), sf::Vector2f(inner, 64.f), "RESET POINTS",
               font, pickupSet ? sf::Color(44, 58, 92) : ButtonOff);

        const sf::Color keyColor(190, 205, 225);
        const char* keys[][2] = {{"WASD / Arrows", "move"}, {"Space", "set a point"}, {"-  +", "fare"},
                                 {"[  ]", "time"}, {"Enter", "start"}, {"Backspace", "reset"}};
        float keyY = 680.f;
        line("KEYBOARD", 16, UIPalette::NeonGold, keyY);
        for (const auto& k : keys) {
            keyY += 30.f;
            line(k[0], 17, keyColor, keyY);
            sf::Text action(font, k[1], 17);
            action.setFillColor(keyColor);
            action.setPosition(sf::Vector2f(left + 150.f, keyY));
            window.draw(action);
        }

        // Footer
        sf::Text foot(font, "ESC / C  to return to Dashboard", 13);
        foot.setFillColor(UIPalette::TextSub);
        sf::FloatRect fb = foot.getLocalBounds();
        foot.setOrigin(sf::Vector2f(fb.position.x + fb.size.x / 2.f, 0));
        foot.setPosition(sf::Vector2f(cx, ws.y - 30.f));
        window.draw(foot);
    }

    // ===================== UPGRADE SCREEN (Garage) =====================

    namespace {
        // Prices per level, and one price for everything else
        const int SpeedCosts[3] = {300, 500, 800};
        const int FuelCosts[3]  = {200, 350, 600};
        const int ArmorCosts[3] = {250, 400, 650};
        constexpr int TURBO_COST = 1000;
        constexpr int PAINT_COST = 150;

        // Price of the next level of upgrade 1-4, or -1 if there is none left to buy
        int upgradeCost(const UserProfile& u, int option) {
            switch (option) {
                case 1: return u.getSpeedUpgrade() < 3 ? SpeedCosts[u.getSpeedUpgrade()] : -1;
                case 2: return u.getFuelUpgrade() < 3 ? FuelCosts[u.getFuelUpgrade()] : -1;
                case 3: return u.getArmorUpgrade() < 3 ? ArmorCosts[u.getArmorUpgrade()] : -1;
                default: return u.getTurboUpgrade() > 0 ? -1 : TURBO_COST;
            }
        }
    }

    // Buys option 1-4 (upgrades) or 5-9 (paint colours)
    void UpgradeScreen::purchase(int option) {
        UserProfile& u = AuthManager::getCurrentUser();
        const int earnings = u.getTotalEarnings();
        selected = option;

        auto refuse = [&](const std::string& why) {
            SoundManager::play(SFX::Error);
            statusMsg = why;
            statusTimer = 3.5f;
        };
        auto buy = [&](int cost, const std::string& what, auto apply) {
            if (cost < 0) return refuse("MAX LEVEL reached for " + what + "!");
            if (earnings < cost)
                return refuse("Not enough balance! Need " + std::to_string(cost) + " TK for " + what + ".");
            u.spendEarnings(cost);
            apply();
            AuthManager::saveUpgrades();
            SoundManager::play(SFX::Success);
            statusMsg = "Purchased: " + what + "!  Balance: " + std::to_string(u.getTotalEarnings()) + " TK";
            statusTimer = 3.f;
        };

        const int cost = option < FirstPaint ? upgradeCost(u, option) : PAINT_COST;
        if (option == 1) buy(cost, "Speed Engine", [&]{ u.setSpeedUpgrade(u.getSpeedUpgrade() + 1); });
        else if (option == 2) buy(cost, "Fuel Tank", [&]{ u.setFuelUpgrade(u.getFuelUpgrade() + 1); });
        else if (option == 3) buy(cost, "Armor Plating", [&]{ u.setArmorUpgrade(u.getArmorUpgrade() + 1); });
        else if (option == 4) {
            if (cost < 0) refuse("Turbo is already unlocked!");
            else buy(cost, "Permanent Turbo", [&]{ u.setTurboUpgrade(1); });
        } else {
            static const std::string names[5] = {"Classic Yellow", "Crystal Blue", "Racing Red", "Royal Gold", "Night Shadow"};
            const int idx = option - FirstPaint;
            if (u.getPaintIndex() == idx) refuse("Your rickshaw is already painted " + names[idx] + ".");
            else buy(cost, "Paint: " + names[idx], [&]{ u.setPaintIndex(idx); });
        }
    }

    ScreenState* UpgradeScreen::handleInput(const sf::Event& event) {
        const int clicked = spots.handle(event);
        if (clicked == Back) {
            SoundManager::play(SFX::Click);
            return new DashboardScreen();
        }
        if (clicked == BuyPaint) purchase(selected);
        else if (clicked >= FirstPaint) {      // a colour is chosen first, then bought
            SoundManager::play(SFX::Click);
            selected = clicked;
        } else if (clicked != Ui::Hotspots::None) purchase(clicked);

        if (const auto* kp = event.getIf<sf::Event::KeyPressed>()) {
            // Escape / Back returns to dashboard
            if (kp->code == sf::Keyboard::Key::Escape || kp->code == sf::Keyboard::Key::Backspace) {
                SoundManager::play(SFX::Click);
                return new DashboardScreen();
            }

            const int digit = digitOf(kp->code);
            if (digit >= 1) purchase(digit);
            // Arrow keys move selection
            else if (kp->code == sf::Keyboard::Key::Down) {
                selected = std::min(9, selected + 1);
                SoundManager::play(SFX::Click);
            }
            else if (kp->code == sf::Keyboard::Key::Up) {
                selected = std::max(1, selected - 1);
                SoundManager::play(SFX::Click);
            }
            else if (kp->code == sf::Keyboard::Key::Enter && selected > 0) purchase(selected);
        }
        return this;
    }

    void UpgradeScreen::render(sf::RenderWindow& window, const sf::Font& font) {
        animTimer += 1.f / 60.f;
        if (statusTimer > 0.f) statusTimer -= 1.f / 60.f;

        const sf::Vector2f ws = window.getView().getSize();
        const float cx = std::round(ws.x / 2.f);

        drawBackground(window, 0.f);
        drawAnimatedNeonBackground(window, animTimer, true);
        spots.clear();
        drawBackButton(window, spots, Back, font);

        UserProfile& u = AuthManager::getCurrentUser();
        int earnings = u.getTotalEarnings();

        // Header
        drawNeonPanel(window, sf::Vector2f(cx - 460.f, 25.f), sf::Vector2f(920.f, 90.f), UIPalette::NeonGold);
        sf::Text title(font, "RICKSHAW GARAGE / UPGRADES", 32);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(UIPalette::TextMain);
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin(sf::Vector2f(tb.position.x + tb.size.x / 2.f, 0));
        title.setPosition(sf::Vector2f(cx, 36.f));
        window.draw(title);

        sf::Text bal(font, "BALANCE: " + std::to_string(earnings) + " TK", 20);
        bal.setFillColor(UIPalette::NeonGold);
        bal.setStyle(sf::Text::Bold);
        sf::FloatRect bb = bal.getLocalBounds();
        bal.setOrigin(sf::Vector2f(bb.position.x + bb.size.x / 2.f, 0));
        bal.setPosition(sf::Vector2f(cx, 80.f));
        window.draw(bal);

        // Upgrade option cards
        struct Opt {
            std::string key, name, desc;
            int level; sf::Color col, buy; int id;
        };
        Opt opts[4] = {
            {"1", "Speed Engine",   "Higher top speed",        u.getSpeedUpgrade(), UIPalette::NeonPink,  UIPalette::NeonPink, 1},
            {"2", "Fuel Tank",      "Bigger fuel capacity",    u.getFuelUpgrade(),  UIPalette::NeonCyan2, sf::Color(0, 160, 180), 2},
            {"3", "Armor Plating",  "Reduces damage taken",    u.getArmorUpgrade(), UIPalette::NeonGold,  sf::Color(200, 112, 64), 3},
            {"4", "Permanent Turbo","Boost unlocked (1-time)", u.getTurboUpgrade(), UIPalette::NeonPink2, sf::Color(190, 40, 188), 4}
        };

        // Two cards in a row, so the garage also fits a phone held sideways
        const float cardW = 450.f, cardH = 124.f, gap = 20.f;
        const float startY = 136.f;
        const float paintY = startY + 2 * (cardH + gap);
        for (int i = 0; i < 4; ++i) {
            const float x = cx - cardW - gap / 2.f + (i % 2) * (cardW + gap);
            const float y = startY + (i / 2) * (cardH + gap);
            bool hover = (selected == opts[i].id);
            drawNeonCard(window, sf::Vector2f(x, y), sf::Vector2f(cardW, cardH),
                         hover ? opts[i].col : sf::Color(70, 80, 100));

            sf::Text knum(font, opts[i].key, 22);
            knum.setStyle(sf::Text::Bold);
            knum.setFillColor(hover ? opts[i].col : UIPalette::TextSub);
            knum.setPosition(sf::Vector2f(x + 18.f, y + 18.f));
            window.draw(knum);

            sf::Text nm(font, opts[i].name, 22);
            nm.setStyle(sf::Text::Bold);
            nm.setFillColor(opts[i].col);
            nm.setPosition(sf::Vector2f(x + 50.f, y + 14.f));
            window.draw(nm);

            sf::Text dc(font, opts[i].desc, 14);
            dc.setFillColor(UIPalette::TextSub);
            dc.setPosition(sf::Vector2f(x + 50.f, y + 45.f));
            window.draw(dc);

            // Level reached, and the price on a button
            const int cost = upgradeCost(u, opts[i].id);
            sf::Text levelTxt(font, opts[i].id == 4 ? (cost < 0 ? "UNLOCKED" : "Not unlocked yet")
                                                    : "Level " + std::to_string(opts[i].level) + " / 3", 14);
            levelTxt.setFillColor(cost < 0 ? UIPalette::NeonCyan2 : UIPalette::NeonGold);
            levelTxt.setPosition(sf::Vector2f(x + 50.f, y + cardH - 34.f));
            window.draw(levelTxt);

            const sf::Vector2f buyPos(x + cardW - 178.f, y + 32.f), buySize(160.f, 60.f);
            if (cost >= 0)
                button(window, spots, opts[i].id, buyPos, buySize, "BUY  " + std::to_string(cost) + " TK", font,
                       earnings >= cost ? opts[i].buy : ButtonOff);
            else if (opts[i].id != 4)
                drawCentered(window, font, "MAX LEVEL", 15, UIPalette::NeonCyan2,
                             buyPos.x + buySize.x / 2.f, buyPos.y + buySize.y / 2.f, true);
        }

        // Paint schemes row
        drawNeonPanel(window, sf::Vector2f(cx - 460.f, paintY),
                      sf::Vector2f(920.f, 140.f), UIPalette::NeonCyan);
        sf::Text ph(font, "PAINT COLORS   150 TK each  (keys 5-9)", 18);
        ph.setStyle(sf::Text::Bold);
        ph.setFillColor(UIPalette::NeonCyan2);
        ph.setPosition(sf::Vector2f(cx - 440.f, paintY + 14.f));
        window.draw(ph);

        sf::Color paintCols[5] = {
            sf::Color(255, 215, 0),   // classic yellow
            sf::Color(60, 160, 255),  // crystal blue
            sf::Color(235, 60, 60),   // racing red
            sf::Color(233, 150, 104), // royal gold
            sf::Color(70, 70, 90)     // night shadow
        };
        std::string paintNames[5] = {"Yellow", "Blue", "Red", "Gold", "Shadow"};
        if (selected >= FirstPaint && selected != FirstPaint + u.getPaintIndex())
            button(window, spots, BuyPaint, sf::Vector2f(cx + 185.f, paintY + 10.f),
                   sf::Vector2f(255.f, 42.f), "BUY " + paintNames[selected - FirstPaint] + "  150 TK", font,
                   earnings >= PAINT_COST ? UIPalette::NeonPink : ButtonOff, animTimer);
        const float pY = paintY + 66.f;
        const sf::Vector2f chipSize(160.f, 56.f);
        for (int i = 0; i < 5; ++i) {
            const float px = cx - 440.f + i * 180.f;
            bool sel = (u.getPaintIndex() == i);
            const sf::FloatRect area(sf::Vector2f(px, pY), chipSize);
            spots.add(FirstPaint + i, area);
            const bool chosen = selected == FirstPaint + i || spots.contains(area);
            sf::RectangleShape chip(chipSize);
            chip.setFillColor(paintCols[i]);
            chip.setOutlineThickness(sel || chosen ? 3.f : 1.5f);
            chip.setOutlineColor(chosen ? UIPalette::NeonCyan2 : sel ? sf::Color::White : sf::Color(120, 130, 150));
            chip.setPosition(sf::Vector2f(px, pY));
            window.draw(chip);

            const sf::Color ink = i == 4 ? sf::Color::White : sf::Color::Black;
            drawCentered(window, font, std::to_string(5 + i) + " " + paintNames[i], 15, ink, px + 80.f,
                         pY + (sel ? 20.f : 28.f), true);
            if (sel) drawCentered(window, font, "IN USE", 12, ink, px + 80.f, pY + 40.f, true);
        }

        // Footer / status
        if (statusTimer > 0.f) {
            sf::Text st(font, statusMsg, 17);
            st.setFillColor(UIPalette::NeonCyan2);
            sf::FloatRect stb = st.getLocalBounds();
            st.setOrigin(sf::Vector2f(stb.position.x + stb.size.x / 2.f, stb.position.y + stb.size.y / 2.f));
            st.setPosition(sf::Vector2f(cx, paintY + 162.f));
            window.draw(st);
        }

        sf::Text foot(font, "ESC / Backspace to return to Dashboard", 13);
        foot.setFillColor(UIPalette::TextSub);
        sf::FloatRect fb = foot.getLocalBounds();
        foot.setOrigin(sf::Vector2f(fb.position.x + fb.size.x / 2.f, 0));
        foot.setPosition(sf::Vector2f(cx, ws.y - 30.f));
        window.draw(foot);
    }
}
