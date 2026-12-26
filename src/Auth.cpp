#include "../include/Auth.h"
#include "../include/Campus.h"
#include "../include/SoundManager.h"
#include "../include/PasswordHash.h"
#include "../include/SafeFile.h"
#include "../include/SpecialMissions.h"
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
          speedUpgrade(0), fuelUpgrade(0), armorUpgrade(0), turboUpgrade(0), paintIndex(0),
          specialStars(0) {}
    UserProfile::UserProfile(string u, string h, int e, int m, int s, int spd, int f, int ar, int tb, int pnt, int stars)
        : username(u), passwordHash(h), totalEarnings(e), unlockedMission(m), highestScore(s),
          speedUpgrade(spd), fuelUpgrade(f), armorUpgrade(ar), turboUpgrade(tb), paintIndex(pnt), specialStars(stars) {}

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

    bool UserProfile::hasSpecials() const { return unlockedMission >= SpecialsUnlockedAt; }
    int UserProfile::getStars(SpecialRide ride) const { return specialStars >> (2 * (int)ride) & 3; }
    int UserProfile::getAllStars() const {
        int sum = 0;
        for (int i = 0; i < SpecialRideCount; ++i) sum += getStars((SpecialRide)i);
        return sum;
    }
    void UserProfile::recordStars(SpecialRide ride, int stars) {
        if (stars > 3) stars = 3;
        if (stars > getStars(ride)) specialStars += (stars - getStars(ride)) << (2 * (int)ride);
    }

    // ===================== Account file helpers =====================
    //
    // users.txt holds one account per line, fields separated by spaces:
    //   username secret earnings unlockedMission score speed fuel armor turbo paint specialStars
    // "secret" is an Argon2id hash string; accounts created before hashing still
    // hold the old bitset encoding until their next successful login.

    namespace {
        struct UserRecord {
            string username, secret;
            int e = 0, m = 1, s = 0;
            int spd = 0, fuel = 0, ar = 0, tb = 0, pnt = 0;
            int stars = 0;
        };

        void readProgress(istream& in, UserRecord& r) {
            in >> r.e >> r.m >> r.s;
            // Extended upgrade fields (backward compatible: default 0 if absent)
            in >> r.spd >> r.fuel >> r.ar >> r.tb >> r.pnt;
            // Added with the special rides
            in >> r.stars;
            if (r.stars < 0 || r.stars >= 1 << (2 * SpecialRideCount)) r.stars = 0;
        }

        // Parses one line; returns false for lines without username + secret.
        bool parseRecord(const string& line, UserRecord& r) {
            istringstream iss(line);
            if (!(iss >> r.username >> r.secret)) return false;
            readProgress(iss, r);
            return true;
        }

        string formatProgress(const UserProfile& u) {
            ostringstream os;
            os << u.getTotalEarnings() << " " << u.getUnlockedMission()
               << " " << u.getHighestScore()
               << " " << u.getSpeedUpgrade() << " " << u.getFuelUpgrade()
               << " " << u.getArmorUpgrade() << " " << u.getTurboUpgrade()
               << " " << u.getPaintIndex() << " " << u.getPackedStars();
            return os.str();
        }

        string formatRecord(const UserProfile& u) {
            return u.getUsername() + " " + u.getPasswordHash() + " " + formatProgress(u);
        }

        UserProfile profileOf(const UserRecord& r) {
            return UserProfile(r.username, r.secret, r.e, r.m, r.s, r.spd, r.fuel, r.ar, r.tb, r.pnt, r.stars);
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
    OnlineAccounts* AuthManager::online = nullptr;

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

            currentUser = profileOf(r);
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

    string AuthManager::progressOf(const string& username, const string& password) {
        vector<string> lines;
        if (!Password::init() || SafeFile::readLines(usersFile, lines) == SafeFile::ReadResult::Error) return "";
        for (const auto& line : lines) {
            UserRecord r;
            if (parseRecord(line, r) && r.username == username && Password::verify(r.secret, password))
                return formatProgress(profileOf(r));
        }
        return "";
    }

    bool AuthManager::adoptAccount(const OnlineAccounts::Account& account, const string& password) {
        UserRecord r;
        r.username = account.username;
        istringstream progress(account.progress);
        readProgress(progress, r);
        r.secret = Password::hash(password);
        if (r.username.empty() || r.secret.empty()) return false;
        currentUser = profileOf(r);
        isLoggedIn = true;
        if (!saveProgress(0, r.m, r.s)) cerr << "[AUTH] No copy of the account could be kept on this device\n";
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

    bool AuthManager::saveSpecialRide(SpecialRide ride, int stars, int fare) {
        if (!isLoggedIn) return false;
        currentUser.recordStars(ride, stars);
        return saveProgress(fare, currentUser.getUnlockedMission(), currentUser.getHighestScore());
    }

    namespace {
        // 0-9 for a number key, above the letters or on the number pad; else -1
        int digitOf(sf::Keyboard::Key key) {
            using Key = sf::Keyboard::Key;
            if (key >= Key::Num0 && key <= Key::Num9) return (int)key - (int)Key::Num0;
            if (key >= Key::Numpad0 && key <= Key::Numpad9) return (int)key - (int)Key::Numpad0;
            return -1;
        }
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
            // An account server may know accounts that this device doesn't
            if (!AuthManager::getOnlineAccounts() && !AuthManager::userExists(uname))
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
        asked = false;
    }

    void LoginScreen::askServer() {
        OnlineAccounts::Request request;
        request.registering = form == Form::Register;
        request.username = uname;
        request.password = pass;
        if (!request.registering) request.progress = AuthManager::progressOf(uname, pass);
        AuthManager::getOnlineAccounts()->ask(request);
        asked = true;
    }

    void LoginScreen::readServer() {
        using Answer = OnlineAccounts::Answer;
        OnlineAccounts::Account account;
        const Answer answer = AuthManager::getOnlineAccounts()->answer(account);
        const bool registering = form == Form::Register;
        switch (answer) {
            case Answer::Waiting:
                return;
            case Answer::Ok:
                if (!AuthManager::adoptAccount(account, pass)) return fail("Something went wrong. Please try again.");
                return enter();
            case Answer::NameTaken:
                return fail("\"" + uname + "\" is already registered.", true);
            case Answer::TooManyTries:
                return fail("Too many tries. Please wait a few minutes.");
            case Answer::WrongPassword:
            case Answer::NoAccount:
            case Answer::Unreachable:
                break;
        }
        // An account kept on this device still opens, and so does a new one without a server
        if (registering || AuthManager::userExists(uname)) return finish();
        if (answer == Answer::NoAccount) return fail("There is no account named \"" + uname + "\".", true);
        if (answer == Answer::Unreachable) return fail("The account server can't be reached. Check your internet.");
        field = Field::Password;
        fail("Wrong password. Please try again.");
    }

    void LoginScreen::finish() {
        const bool registering = form == Form::Register;
        if (registering && !AuthManager::registerUser(uname, pass))
            return fail("The account could not be created. Please try again.");
        if (!AuthManager::loginUser(uname, pass)) {
            field = Field::Password;
            return fail("Wrong password. Please try again.");
        }
        enter();
    }

    void LoginScreen::enter() {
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
            if (++framesWaited <= 2) return this;
            if (!AuthManager::getOnlineAccounts()) finish();
            else if (!asked) askServer();
            else readServer();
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

    // ===================== DASHBOARD SCREEN =====================

    ScreenState* DashboardScreen::handleInput(const sf::Event& event) {
        int chosen = spots.handle(event);
        if (const auto* kp = event.getIf<sf::Event::KeyPressed>()) {
            const int digit = digitOf(kp->code);
            if (digit >= 1 && digit <= 5) chosen = Mission1 + digit - 1;
            else if (kp->code == sf::Keyboard::Key::U || kp->code == sf::Keyboard::Key::G) chosen = Garage;
            else if (kp->code == sf::Keyboard::Key::C) chosen = CustomRide;
            else if (kp->code == sf::Keyboard::Key::S) chosen = Specials;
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
        if (chosen == Specials) return new SpecialScreen();
        AuthManager::logout();
        return new LoginScreen();
    }

    // ===================== SPECIAL RIDES =====================

    bool SpecialScreen::isOpening() {
        const UserProfile& user = AuthManager::getCurrentUser();
        return user.hasSpecials() && user.getAllStars() == 0;
    }

    ScreenState* SpecialScreen::handleInput(const sf::Event& event) {
        int chosen = spots.handle(event);
        if (const auto* kp = event.getIf<sf::Event::KeyPressed>()) {
            const int digit = digitOf(kp->code);
            if (digit >= 1 && digit <= SpecialRideCount) chosen = Ride1 + digit - 1;
            else if (kp->code == sf::Keyboard::Key::Escape) chosen = Back;
        }
        if (chosen == Ui::Hotspots::None) return this;
        if (chosen <= Ride6 && !AuthManager::getCurrentUser().hasSpecials()) {
            SoundManager::play(SFX::Error);
            noticeTimer = 3.0f;
            return this;
        }
        SoundManager::play(SFX::Click);
        if (chosen <= Ride6) return new PlayingScreen(static_cast<SpecialRide>(chosen - Ride1));
        return new DashboardScreen();
    }

    ScreenState* SpecialScreen::update(float dt) {
        animTimer += dt;
        if (noticeTimer > 0.f) noticeTimer -= dt;
        // A sound for each lock that falls (render() drops them at the same moments)
        if (isOpening() && chimes < SpecialRideCount && animTimer > 0.6f + 0.22f * chimes) {
            SoundManager::play(++chimes == SpecialRideCount ? SFX::Complete : SFX::Click);
        }
        return this;
    }

    // ===================== PLAYING SCREEN =====================

    ScreenState* PlayingScreen::handleInput(const sf::Event& event) {
        clicked = spots.handle(event);
        return this;
    }

    // ===================== CUSTOM MISSION BUILDER =====================

    namespace {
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
            const sf::Vector2f onMap = (spots.mousePosition() - mapArea.position).componentWiseDiv(mapArea.size);
            cursorX = onMap.x * CampusSize.x;
            cursorY = onMap.y * CampusSize.y;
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

    // ===================== UPGRADE SCREEN (Garage) =====================

    // Price of the next level of upgrade 1-4, or -1 if there is none left to buy
    int UpgradeScreen::price(const UserProfile& u, int option) {
        static const int speed[3] = {300, 500, 800}, fuel[3] = {200, 350, 600}, armor[3] = {250, 400, 650};
        switch (option) {
            case 1: return u.getSpeedUpgrade() < 3 ? speed[u.getSpeedUpgrade()] : -1;
            case 2: return u.getFuelUpgrade() < 3 ? fuel[u.getFuelUpgrade()] : -1;
            case 3: return u.getArmorUpgrade() < 3 ? armor[u.getArmorUpgrade()] : -1;
            default: return u.getTurboUpgrade() > 0 ? -1 : 1000;
        }
    }

    const char* UpgradeScreen::paintName(int index) {
        static const char* names[5] = {"Classic Yellow", "Crystal Blue", "Racing Red", "Royal Gold", "Night Shadow"};
        return names[index];
    }

    const char* UpgradeScreen::upgradeName(int option) {
        static const char* names[4] = {"Faster gears", "Bigger fuel tank", "Stronger body", "Turbo"};
        return names[option - 1];
    }

    // Buys option 1-4 (upgrades) or 5-9 (paint colours)
    void UpgradeScreen::purchase(int option) {
        UserProfile& u = AuthManager::getCurrentUser();
        const int earnings = u.getTotalEarnings();
        selected = option;

        auto refuse = [&](const std::string& why) {
            SoundManager::play(SFX::Error);
            statusMsg = why;
            refused = true;
            statusTimer = 3.5f;
        };
        auto buy = [&](int cost, const std::string& what, auto apply) {
            if (cost < 0) return refuse("There is nothing more to buy here.");
            if (earnings < cost) return refuse("You need " + std::to_string(cost - earnings) + " TK more. Rides earn TK.");
            u.spendEarnings(cost);
            apply();
            AuthManager::saveUpgrades();
            SoundManager::play(SFX::Success);
            statusMsg = what + ": done! You have " + std::to_string(u.getTotalEarnings()) + " TK left.";
            refused = false;
            statusTimer = 3.f;
        };

        const int cost = option < FirstPaint ? price(u, option) : PaintPrice;
        if (option == 1) buy(cost, upgradeName(1), [&]{ u.setSpeedUpgrade(u.getSpeedUpgrade() + 1); });
        else if (option == 2) buy(cost, upgradeName(2), [&]{ u.setFuelUpgrade(u.getFuelUpgrade() + 1); });
        else if (option == 3) buy(cost, upgradeName(3), [&]{ u.setArmorUpgrade(u.getArmorUpgrade() + 1); });
        else if (option == 4) buy(cost, upgradeName(4), [&]{ u.setTurboUpgrade(1); });
        else {
            const int idx = option - FirstPaint;
            if (u.getPaintIndex() == idx) refuse("Your rickshaw already wears " + std::string(paintName(idx)) + ".");
            else buy(cost, paintName(idx), [&]{ u.setPaintIndex(idx); });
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
}
