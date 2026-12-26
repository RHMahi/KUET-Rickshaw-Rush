// How the menu screens look. What their buttons and keys do is in Auth.cpp.
#include "../include/Auth.h"
#include "../include/Campus.h"
#include "../include/RickshawModel.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace KUET {

    using namespace Enamel;
    using namespace Ui;
    using Art::Icon;
    using Point = sf::Vector2f;

    namespace {
        constexpr float FrameTime = 1.f / 60.f;
        constexpr float HoodEdge = 50.f;     // the fringe takes up the top of every menu

        bool isUpright(sf::Vector2u window) { return window.y > window.x; }
        bool isUpright(const sf::RenderTarget& target) {
            const Point size = target.getView().getSize();
            return size.y > size.x;
        }

        // The player's own rickshaw, `scale` times as large as in the game
        void drawRide(sf::RenderTarget& target, int paint, Point at, float scale, float heading, float rolled = 0.f) {
            const sf::View menu = target.getView();
            sf::View close = menu;
            close.setSize(menu.getSize() / scale);
            close.setCenter((menu.getCenter() - at) / scale);
            target.setView(close);
            RickshawPose pose;
            pose.paint(paint);
            pose.heading = heading;
            pose.wheelTurn = rolled;
            pose.pedalTurn = rolled * 0.4f;
            drawRickshaw(target, pose);
            target.setView(menu);
        }

        // A tarred road with a painted middle line
        void drawRoad(Painter& paint, Point from, Point to, float width) {
            const Point way = (to - from).normalized(), side = way.perpendicular() * (width / 2.f);
            paint.line(from, to, width + 6.f, sf::Color(196, 160, 98));
            paint.line(from, to, width, sf::Color(52, 60, 72));
            for (Point edge : {side, -side}) paint.line(from + edge * 0.84f, to + edge * 0.84f, 1.6f, faded(Cream, 0.55f));
            for (float d = 6.f; d + 14.f < (to - from).length(); d += 28.f)
                paint.line(from + way * d, from + way * (d + 14.f), 2.6f, Yellow);
        }

        // The largest size, up to `size`, at which the words fit
        float fitting(const sf::RenderTarget& target, Face face, const std::string& words, float size, float width) {
            return std::min(size, size * width / std::max(1.f, textWidth(target, face, words, size)));
        }

        std::string taka(int amount) { return std::to_string(amount) + " TK"; }
    }

    // ===================== Login and register =====================

    sf::Vector2f LoginScreen::neededSize(sf::Vector2u) const { return {580.f, 664.f}; }

    void LoginScreen::render(sf::RenderTarget& target) {
        animTimer += FrameTime;
        cursorTimer += FrameTime;

        const Point ws = target.getView().getSize();
        const float cx = std::round(ws.x / 2.f), top = std::round((ws.y - 664.f) / 2.f);
        const float width = 420.f, left = cx - width / 2.f;
        const bool registering = form == Form::Register;
        const bool busy = status != Status::Idle;
        spots.clear();

        const Point plate(cx - 250.f, top + 176.f), plateSize(500.f, 440.f);
        Art::neonRickshaw(target, animTimer, {plate, plateSize});
        Art::valance(target, animTimer);

        lettering(target, Phrase::Logo, 70.f, {cx, top + 94.f});
        title(target, "KUET Rickshaw Rush", 25.f, {cx, top + 152.f}, Align::Centre, Cream);

        Art::plate(target, plate, plateSize);

        // Log in | Register
        struct Tab { Button id; const char* label; bool active; };
        const Tab tabs[2] = {{LogInTab, "Log in", !registering}, {RegisterTab, "Register", registering}};
        const float tabY = plate.y + 28.f;
        Painter track;
        track.roundRect({left, tabY}, {width, 42.f}, 11.f, sf::Color(4, 28, 40));
        for (int i = 0; i < 2; ++i) {
            const sf::FloatRect area({left + i * width / 2.f, tabY}, {width / 2.f, 42.f});
            spots.add(tabs[i].id, area);
            if (tabs[i].active)
                track.roundRect(area.position + Point(3.f, 3.f), area.size - Point(6.f, 6.f), 9.f, Yellow, Gold);
        }
        track.draw(target);
        for (int i = 0; i < 2; ++i) {
            const sf::FloatRect area({left + i * width / 2.f, tabY}, {width / 2.f, 42.f});
            const bool lit = !busy && spots.contains(area);
            text(target, Face::Bold, tabs[i].label, 18.f, tabs[i].active ? Night : lit ? Cream : Soft, area.getCenter(), Align::Centre);
        }

        const bool cursorVisible = !busy && std::fmod(cursorTimer, 1.f) < 0.55f;
        auto field = [&](Button id, Field which, const char* label, const std::string& value, float y, bool secret) {
            const Point pos(left, y), size(width, 44.f);
            const bool focused = this->field == which;
            spots.add(id, {pos - Point(0.f, 24.f), size + Point(0.f, 24.f)});
            input(target, pos, size, focused, label);
            const bool toggle = which == Field::Password;
            std::string shown = secret && !showPassword ? std::string(value.size(), '*') : value;
            // Long text: show the end, where the player is typing
            while (!shown.empty() && textWidth(target, Face::Text, shown, 20.f) > width - (toggle ? 90.f : 36.f)) shown.erase(0, 1);
            const float end = text(target, Face::Text, shown, 20.f, Cream, {left + 15.f, y + 22.f}).size.x;
            if (focused && cursorVisible) {
                Painter caret;
                caret.rect({left + 17.f + end, y + 11.f}, {2.f, 22.f}, Yellow);
                caret.draw(target);
            }
            if (toggle) {
                const sf::FloatRect area({left + width - 68.f, y}, {68.f, size.y});
                spots.add(ShowPassword, area);
                text(target, Face::Bold, showPassword ? "Hide" : "Show", 15.f, !busy && spots.contains(area) ? Cream : Yellow,
                     area.getCenter(), Align::Centre);
            }
        };

        float buttonY = plate.y + 270.f;
        if (registering) {
            field(UsernameBox, Field::Username, "Username", uname, plate.y + 102.f, false);
            text(target, Face::Text, "3-20 letters, digits, _ . or -", 14.f, Soft, {left + width, plate.y + 89.f}, Align::Right);
            field(PasswordBox, Field::Password, "Password", pass, plate.y + 174.f, true);
            field(AgainBox, Field::Again, "Password again", again, plate.y + 246.f, true);
            buttonY = plate.y + 306.f;
        } else {
            field(UsernameBox, Field::Username, "Username", uname, plate.y + 112.f, false);
            field(PasswordBox, Field::Password, "Password", pass, plate.y + 194.f, true);
        }

        // Where the player stands
        const char* label = status == Status::Idle ? "Not logged in"
                          : status == Status::Working ? (registering ? "Signing up..." : "Logging in...")
                                                      : (registering ? "Signed up" : "Logged in");
        const sf::Color color = status == Status::Idle ? Soft : status == Status::Working ? Yellow : sf::Color(120, 232, 160);

        const char* action = registering ? "Create account" : "Log in";
        const Point buttonPos(left, buttonY), buttonSize(width, 52.f);
        if (busy) {
            buttonFace(target, buttonPos, buttonSize, Style::Off);
            text(target, Face::Bold, label, 19.f, Soft,
                 {cx, buttonY + 24.f}, Align::Centre);
        } else {
            button(target, spots, Submit, buttonPos, buttonSize, action, Style::Primary, "Enter");
        }

        // What went wrong, then a link to the other form
        const float below = registering ? 0.f : 14.f;
        if (!message.empty())
            text(target, Face::Bold, message, fitting(target, Face::Bold, message, 16.f, 460.f), Warning, {cx, buttonY + 70.f + below / 2.f}, Align::Centre);
        if (!busy) {
            const std::string link = offerSwitch ? (registering ? "Log in to it" : "Register it now")
                                                 : (registering ? "Have an account? Log in" : "New here? Register");
            const sf::FloatRect area({cx - 130.f, buttonY + 78.f + below}, {260.f, 28.f});
            spots.add(SwitchForm, area);
            text(target, Face::Bold, link, 16.f, spots.contains(area) ? Cream : Yellow, area.getCenter(), Align::Centre);
        }

        pill(target, label, color, {cx, plate.y + plateSize.y + 26.f}, Align::Centre);
    }

    // ===================== Dashboard =====================

    namespace {
        struct Ride {
            const char* to; const char* passenger; const char* from;
            int fare, seconds;
            bool noDamage; int fuel; bool noBoost;
        };
        // The same rides as in Missions.h
        const Ride rides[5] = {
            {"CSE Building",      "Rahim",   "Main Gate",     50, 60, false, 0, false},
            {"KUET Library",      "Sultana", "CSE Building",  75, 50, true, 0, false},
            {"Shaheed Minar",     "Shahid",  "KUET Library",  60, 55, false, 50, false},
            {"Amar Ekushey Hall", "Liton",   "Shaheed Minar", 80, 40, false, 0, true},
            {"Main Gate",         "Guard",   "Ekushey Hall", 150, 70, true, 40, true},
        };

        struct Rule { Icon icon; std::string words; };
        std::vector<Rule> rulesOf(const Ride& ride) {
            std::vector<Rule> rules;
            if (ride.noDamage) rules.push_back({Icon::Shield, "No damage"});
            if (ride.fuel) rules.push_back({Icon::Drop, "Fuel " + std::to_string(ride.fuel) + "%+"});
            if (ride.noBoost) rules.push_back({Icon::Speed, "No boost"});
            return rules;
        }
    }

    sf::Vector2f DashboardScreen::neededSize(sf::Vector2u window) const {
        return isUpright(window) ? Point(660.f, 1186.f) : Point(1210.f, 716.f);
    }

    void DashboardScreen::render(sf::RenderTarget& target) {
        animTimer += FrameTime;
        if (noticeTimer > 0.f) noticeTimer -= FrameTime;

        const bool tall = isUpright(target);
        const Point ws = target.getView().getSize();
        const float width = tall ? 632.f : 1180.f, height = tall ? 1174.f : 704.f;
        const float left = std::round((ws.x - width) / 2.f);
        const float top = std::max(HoodEdge, std::round((ws.y - height + HoodEdge) / 2.f));
        const UserProfile& user = AuthManager::getCurrentUser();
        const int unlocked = std::min(user.getUnlockedMission(), 5);
        spots.clear();

        Art::backdrop(target, animTimer, width);
        Art::valance(target, animTimer);

        // Who is driving, what they own, and the way out. The right end stays
        // free: the web version has its own buttons there.
        const float headHeight = tall ? 146.f : 92.f;
        Art::plate(target, {left, top}, {width, headHeight});
        const float line = top + 46.f;
        const sf::FloatRect greeting = lettering(target, Phrase::LetsGo, 38.f, {left + 34.f, line}, Align::Left);
        const float nameX = greeting.position.x + greeting.size.x + 26.f, nameRoom = tall ? 190.f : 250.f;
        text(target, Face::Text, newAccount ? "Welcome," : "Welcome back,", 15.f, Soft, {nameX, line - 15.f});
        const std::string name = user.getUsername();
        text(target, Face::Title, name, fitting(target, Face::Title, name, 26.f, nameRoom), Cream, {nameX, line + 9.f});

        const float factsX = tall ? left + 34.f : nameX + nameRoom + 26.f, factsY = tall ? top + 104.f : line;
        const sf::FloatRect money = fact(target, Icon::Coin, taka(user.getTotalEarnings()), 21.f, Yellow, Yellow, {factsX, factsY});
        const sf::FloatRect best = fact(target, Icon::Cup, "Best score " + std::to_string(user.getHighestScore()), 17.f, Pink, Cream,
                                        {money.position.x + money.size.x + 28.f, factsY});
        button(target, spots, LogOut, {tall ? left + width - 150.f : best.position.x + best.size.x + 28.f, factsY - 21.f},
               {116.f, 44.f}, "Log out", Style::Plain);

        // The rides, as stops along one road
        const float routeY = top + headHeight + 12.f, routeHeight = tall ? 730.f : 416.f;
        Art::plate(target, {left, routeY}, {width, routeHeight});
        title(target, "Choose a ride", 25.f, {left + 34.f, routeY + 43.f}, Align::Left);
        if (noticeTimer > 0.f)
            text(target, Face::Bold, "Finish mission " + std::to_string(unlocked) + " to unlock mission " + std::to_string(lockedChosen) + ".",
                 17.f, Warning, {left + width - 34.f, routeY + 44.f}, Align::Right);
        else if (!tall)
            text(target, Face::Text, "Each finished ride unlocks the next stop", 16.f, Soft, {left + width - 34.f, routeY + 44.f}, Align::Right);

        const float disc = tall ? 92.f : 104.f, lead = tall ? 0.f : 108.f;
        const Point pitch = tall ? Point(0.f, 130.f) : Point((width - 40.f - lead) / 5.f, 0.f);
        const Point first = tall ? Point(left + 84.f, routeY + 128.f) : Point(left + 20.f + lead + pitch.x / 2.f, routeY + 128.f);

        // Light under the ride that is pointed at
        Painter road;
        sf::FloatRect areas[5];
        for (int i = 0; i < 5; ++i) {
            const Point at = first + pitch * (float)i;
            areas[i] = tall ? sf::FloatRect({left + 22.f, at.y - 63.f}, {width - 44.f, 126.f})
                            : sf::FloatRect({at.x - pitch.x / 2.f + 2.f, routeY + 68.f}, {pitch.x - 4.f, routeHeight - 88.f});
            spots.add(Mission1 + i, areas[i]);
            if (spots.contains(areas[i])) road.roundRect(areas[i].position, areas[i].size, 12.f, faded(PlateHigh, 0.75f));
        }
        if (tall) drawRoad(road, {first.x, routeY + 70.f}, {first.x, routeY + routeHeight - 18.f}, 40.f);
        else drawRoad(road, {left + 18.f, first.y}, {left + width - 18.f, first.y}, 46.f);
        for (int i = 0; i < 5; ++i) Art::landmark(road, i + 1, first + pitch * (float)i, disc, i < unlocked);
        for (int i = unlocked; i < 5; ++i) {
            const Point at = first + pitch * (float)i + Point(disc * 0.34f, disc * 0.34f);
            road.disc(at, 16.f, Night);
            Art::icon(road, Icon::Lock, at, 17.f, Yellow);
        }
        road.draw(target);

        for (int i = 0; i < 5; ++i) {
            const Ride& ride = rides[i];
            const Point at = first + pitch * (float)i;
            const bool open = i < unlocked, next = i + 1 == unlocked;
            const sf::Color strong = open ? Cream : Soft, value = open ? Yellow : Soft;
            const std::string who = std::string(ride.passenger) + ", from " + ride.from;
            const std::string number = std::to_string(i + 1);
            const Style style = next ? Style::Primary : open ? Style::Plain : Style::Off;
            const auto rules = rulesOf(ride);
            if (tall) {
                const float x = at.x + 66.f;
                text(target, Face::Bold, ride.to, 21.f, strong, {x, at.y - 40.f});
                text(target, Face::Text, who, 16.f, Soft, {x, at.y - 15.f});
                const sf::FloatRect fare = fact(target, Icon::Coin, taka(ride.fare), 17.f, value, value, {x, at.y + 12.f});
                fact(target, Icon::Clock, std::to_string(ride.seconds) + " s", 17.f, Sky, strong, {fare.position.x + fare.size.x + 18.f, at.y + 12.f});
                float ruleX = x;
                for (const Rule& rule : rules) {
                    const sf::FloatRect box = fact(target, rule.icon, rule.words, 15.f, Pink, strong, {ruleX, at.y + 39.f}, Align::Left, Face::Text);
                    ruleX += box.size.x + 16.f;
                }
                button(target, spots, Mission1 + i, {left + width - 150.f, at.y - 38.f}, {116.f, 50.f}, open ? "Ride" : "Locked", style, open ? number : "");
            } else {
                text(target, Face::Bold, ride.to, 20.f, strong, {at.x, at.y + 76.f}, Align::Centre);
                text(target, Face::Text, who, 15.f, Soft, {at.x, at.y + 99.f}, Align::Centre);
                fact(target, Icon::Coin, taka(ride.fare), 17.f, value, value, {at.x - 8.f, at.y + 126.f}, Align::Right);
                fact(target, Icon::Clock, std::to_string(ride.seconds) + " s", 17.f, Sky, strong, {at.x + 14.f, at.y + 126.f});
                for (std::size_t r = 0; r < rules.size(); ++r)
                    fact(target, rules[r].icon, rules[r].words, 15.f, Pink, strong, {at.x - 46.f, at.y + 152.f + r * 21.f}, Align::Left, Face::Text);
                button(target, spots, Mission1 + i, {at.x - 68.f, at.y + 210.f}, {136.f, 48.f}, open ? "Ride" : "Locked", style, open ? number : "");
            }
        }
        // The player's rickshaw waits on the way to the newest stop
        const float bob = std::sin(animTimer * 2.f) * 1.2f;
        const Point newest = first + pitch * (unlocked - 1.f);
        if (!tall) drawRide(target, user.getPaintIndex(), {newest.x - pitch.x / 2.f - (unlocked == 1 ? 26.f : 6.f) + bob, newest.y + 7.f}, 0.95f, 0.f, bob * 0.1f);

        // Special rides, garage and mission builder
        const float tileY = routeY + routeHeight + 12.f, tileHeight = tall ? 164.f : 122.f;
        const float wideTile = tall ? width : 432.f, tileWidth = tall ? (width - 14.f) / 2.f : (width - wideTile - 28.f) / 2.f;
        drawSpecialTile(target, {left, tileY}, {wideTile, tall ? 98.f : tileHeight});
        struct Tile { Button id; Phrase phrase; const char* title; const char* line; const char* key; };
        const Tile tiles[2] = {{Garage, Phrase::Garage, "Garage", "Paint and upgrades", "U"},
                               {CustomRide, Phrase::OwnRoute, "Custom ride", "Practice your own route", "C"}};
        for (int i = 0; i < 2; ++i) {
            const Point pos((tall ? left : left + wideTile + 14.f) + i * (tileWidth + 14.f), tall ? tileY + 110.f : tileY), size(tileWidth, tileHeight);
            const sf::FloatRect area(pos, size);
            spots.add(tiles[i].id, area);
            const bool hover = spots.contains(area);
            const float down = buttonFace(target, pos, size, Style::Plain, hover, hover && spots.isPressed(tiles[i].id));
            const float x = pos.x + (tall ? 26.f : 142.f);
            const Point picture(tall ? pos.x + size.x - 78.f : pos.x + 76.f, pos.y + down + 60.f);
            if (i == 0) {
                drawRide(target, user.getPaintIndex(), picture + Point(0.f, 14.f), 1.12f, 0.5f);
            } else if (!tall) {
                const sf::Color tar(52, 60, 72);
                Painter map;
                map.roundRect(picture - Point(54.f, 36.f), {108.f, 72.f}, 8.f, sf::Color(96, 160, 84), sf::Color(62, 128, 72));
                const Point turns[] = {{-40.f, 18.f}, {0.f, 18.f}, {0.f, -14.f}, {40.f, -14.f}};
                for (int t = 0; t < 3; ++t) map.line(picture + turns[t], picture + turns[t + 1], 9.f, tar);
                for (int t = 1; t < 3; ++t) map.disc(picture + turns[t], 4.5f, tar);
                Art::icon(map, Icon::Person, picture + turns[0] + Point(0.f, -12.f), 20.f, Yellow);
                Art::icon(map, Icon::Pin, picture + turns[3] + Point(0.f, -13.f), 26.f, Red);
                map.draw(target);
            }
            const float base = pos.y + down;
            lettering(target, tiles[i].phrase, 30.f, {x, base + (tall ? 40.f : 34.f)}, Align::Left);
            title(target, tiles[i].title, tall ? 23.f : 20.f, {x, base + (tall ? 80.f : 70.f)}, Align::Left, Cream);
            text(target, Face::Text, tiles[i].line, tall ? 16.f : 15.f, Soft, {x, base + (tall ? 114.f : 97.f)});
            if (showKeys) text(target, Face::Bold, tiles[i].key, 15.f, faded(Cream, 0.7f), {pos.x + size.x - 24.f, base + 26.f}, Align::Centre);
        }
    }

    // ===================== Garage =====================

    sf::Vector2f UpgradeScreen::neededSize(sf::Vector2u window) const {
        return isUpright(window) ? Point(660.f, 1150.f) : Point(1210.f, 690.f);
    }

    // The rickshaw on its stand, and the paints under it
    void UpgradeScreen::drawShowroom(sf::RenderTarget& target, Point pos, Point size) {
        const UserProfile& user = AuthManager::getCurrentUser();
        const bool trying = selected >= FirstPaint && selected != FirstPaint + user.getPaintIndex();
        const int shown = trying ? selected - FirstPaint : user.getPaintIndex();

        const Point stage(size.x, size.y - 176.f);
        inset(target, pos, stage, sf::Color(66, 124, 138));
        Painter floor;
        const Point middle(pos.x + size.x / 2.f, pos.y + stage.y * 0.66f);
        for (int i = 0; i < 24; ++i) {      // sunburst on the wall
            const float a = i * 0.2618f, reach = stage.y * 0.36f;
            floor.triangle(middle - Point(0.f, stage.y * 0.13f), middle + Point(std::cos(a), std::sin(a)) * reach - Point(0.f, stage.y * 0.13f),
                           middle + Point(std::cos(a + 0.13f), std::sin(a + 0.13f)) * reach - Point(0.f, stage.y * 0.13f),
                           faded(Yellow, 0.4f), faded(Yellow, 0.f), faded(Yellow, 0.f));
        }
        floor.ellipse(middle, {stage.y * 0.62f, stage.y * 0.24f}, Red, RedDeep);
        floor.ellipse(middle, {stage.y * 0.57f, stage.y * 0.21f}, Yellow, Gold);
        floor.ellipse(middle, {stage.y * 0.55f, stage.y * 0.20f}, PlateHigh, Plate);
        floor.draw(target);
        drawRide(target, shown, middle + Point(0.f, 6.f), stage.y / 136.f, 0.6f + animTimer * 0.35f);
        text(target, Face::Bold, trying ? "Trying " + std::string(paintName(shown)) : std::string(paintName(shown)), 17.f, Cream,
             {pos.x + 18.f, pos.y + 24.f});

        // The paints
        const float gap = 10.f, chipWidth = (size.x - 4.f * gap) / 5.f, chipY = pos.y + stage.y + 14.f;
        static const char* shortNames[5] = {"Yellow", "Blue", "Red", "Gold", "Shadow"};
        Painter chips;
        for (int i = 0; i < 5; ++i) {
            RickshawPose pose;
            pose.paint(i);
            const sf::FloatRect area({pos.x + i * (chipWidth + gap), chipY}, {chipWidth, 82.f});
            spots.add(FirstPaint + i, area);
            const bool chosen = i == shown, hover = spots.contains(area);
            const Point pot(area.position), potSize(chipWidth, 54.f);
            if (chosen || hover) chips.roundRect(pot - Point(4.f, 4.f), potSize + Point(8.f, 8.f), 13.f, chosen ? Yellow : faded(Cream, 0.6f));
            chips.roundRect(pot, potSize, 10.f, mixed(pose.body, Cream, 0.15f), mixed(pose.body, Night, 0.12f));
            chips.roundRect(pot + Point(0.f, 38.f), {potSize.x, 16.f}, 8.f, pose.hood);
            chips.rect(pot + Point(0.f, 36.f), {potSize.x, 5.f}, pose.trim);
            if (i == user.getPaintIndex()) {
                chips.disc(pot + Point(potSize.x - 16.f, 16.f), 11.f, Night);
                Art::icon(chips, Icon::Tick, pot + Point(potSize.x - 16.f, 16.f), 13.f, Yellow);
            }
        }
        chips.draw(target);
        for (int i = 0; i < 5; ++i) {
            const float x = pos.x + i * (chipWidth + gap) + chipWidth / 2.f;
            text(target, Face::Bold, shortNames[i], 15.f, i == shown ? Yellow : Cream, {x, chipY + 71.f}, Align::Centre);
        }

        const Point buyPos(pos.x, chipY + 104.f), buySize(size.x, 56.f);
        if (trying) {
            const Style style = user.getTotalEarnings() >= PaintPrice ? Style::Primary : Style::Off;
            button(target, spots, BuyPaint, buyPos, buySize, "Paint it " + std::string(paintName(shown)) + "  -  " + taka(PaintPrice), style, "Enter");
        } else {
            text(target, Face::Text, "Pick a paint to try it on. A new coat costs " + taka(PaintPrice) + ".", 16.f, Soft,
                 {pos.x + size.x / 2.f, buyPos.y + 24.f}, Align::Centre);
        }
    }

    void UpgradeScreen::drawUpgrade(sf::RenderTarget& target, int option, Point pos, Point size) {
        const UserProfile& user = AuthManager::getCurrentUser();
        const int levels[4] = {user.getSpeedUpgrade(), user.getFuelUpgrade(), user.getArmorUpgrade(), user.getTurboUpgrade()};
        const int level = levels[option - 1], most = option == 4 ? 1 : 3, cost = price(user, option);
        static const Icon icons[4] = {Icon::Speed, Icon::Drop, Icon::Shield, Icon::Bolt};
        static const sf::Color colours[4] = {Red, Sky, Green, Pink};

        // What it does: now, and after the next level
        auto value = [&](int at) {
            return option == 1 ? "+" + std::to_string(at * 15) + "%" : option == 2 ? std::to_string(100 + at * 50)
                                                                     : "-" + std::to_string(at * 20) + "%";
        };
        static const char* subjects[3] = {"Top speed", "Fuel tank", "Damage taken"};
        std::string line = "2.5x speed, not in special rides";
        if (option < 4) {
            line = std::string(subjects[option - 1]) + ": ";
            if (level > 0 || option == 2) line += "now " + value(level) + (cost < 0 ? "" : ", ");
            if (cost >= 0) line += "next " + value(level + 1);
        }

        inset(target, pos, size, selected == option ? Yellow : sf::Color(66, 124, 138));
        const float middle = pos.y + size.y / 2.f, x = pos.x + 96.f;
        Painter paint;
        const Point badge(pos.x + 50.f, middle);
        paint.disc(badge, 33.f, Yellow, Gold);
        paint.disc(badge, 29.f, mixed(colours[option - 1], Cream, 0.12f), mixed(colours[option - 1], Night, 0.3f));
        Art::icon(paint, icons[option - 1], badge, 32.f, Cream);
        for (int i = 0; i < most; ++i) {        // one lotus for each level
            const Point at(x + 12.f + i * 32.f, middle + 38.f);
            Art::lotus(paint, at, 22.f, i < level ? Yellow : sf::Color(40, 84, 98));
        }
        paint.draw(target);
        text(target, Face::Bold, upgradeName(option), 21.f, Cream, {x, middle - 32.f});
        text(target, Face::Text, line, fitting(target, Face::Text, line, 16.f, size.x - 96.f - 176.f), Soft, {x, middle - 6.f});

        const Point buySize(148.f, 54.f), buyPos(pos.x + size.x - buySize.x - 16.f, middle - 27.f);
        if (cost >= 0)
            button(target, spots, option, buyPos, buySize, taka(cost), user.getTotalEarnings() >= cost ? Style::Primary : Style::Off,
                   std::to_string(option));
        else
            fact(target, Icon::Tick, option == 4 ? "Yours" : "Top level", 17.f, Yellow, Yellow, buyPos + buySize / 2.f, Align::Centre);
    }

    void UpgradeScreen::render(sf::RenderTarget& target) {
        animTimer += FrameTime;
        if (statusTimer > 0.f) statusTimer -= FrameTime;

        const bool tall = isUpright(target);
        const Point ws = target.getView().getSize();
        const float width = tall ? 632.f : 1180.f, height = tall ? 1084.f : 626.f;
        const float left = std::round((ws.x - width) / 2.f);
        const float top = std::max(HoodEdge, std::round((ws.y - height + HoodEdge) / 2.f));
        spots.clear();

        Art::backdrop(target, animTimer, width);
        Art::valance(target, animTimer);
        Art::plate(target, {left, top}, {width, height});

        button(target, spots, Back, {left + 34.f, top + 32.f}, {112.f, 48.f}, "Back", Style::Plain, tall ? "" : "Esc");
        const sf::FloatRect sign = lettering(target, Phrase::Garage, 40.f, {left + 170.f, top + 55.f}, Align::Left);
        if (!tall) title(target, "Garage", 28.f, {sign.position.x + sign.size.x + 22.f, top + 56.f}, Align::Left, Cream);
        const float moneyX = sign.position.x + sign.size.x + (tall ? 26.f : 190.f);
        fact(target, Icon::Coin, taka(AuthManager::getCurrentUser().getTotalEarnings()), 23.f, Yellow, Yellow, {moneyX, top + 56.f});

        const float bodyY = top + 98.f;
        const Point showroom(tall ? width - 68.f : 520.f, tall ? 456.f : 468.f);
        drawShowroom(target, {left + 34.f, bodyY}, showroom);
        const Point shelf = tall ? Point(left + 34.f, bodyY + showroom.y + 10.f) : Point(left + 578.f, bodyY);
        const Point row(tall ? width - 68.f : 568.f, tall ? 106.f : 109.f);
        for (int option = 1; option <= 4; ++option)
            drawUpgrade(target, option, shelf + Point(0.f, (option - 1) * (row.y + 10.f)), row);

        if (statusTimer > 0.f)
            text(target, Face::Bold, statusMsg, 18.f, refused ? Warning : sf::Color(140, 236, 172),
                 {left + width / 2.f, top + height - 38.f}, Align::Centre);
    }

    // ===================== Mission builder =====================

    namespace {
        // The campus is 2000 x 1500
        const Point WideMap(880.f, 660.f), TallMap(608.f, 456.f);
    }

    sf::Vector2f CustomMissionScreen::neededSize(sf::Vector2u window) const {
        return isUpright(window) ? Point(684.f, 980.f) : Point(1310.f, 850.f);
    }

    void CustomMissionScreen::drawMap(sf::RenderTarget& target) {
        const float scale = mapArea.size.x / CampusSize.x;
        auto at = [&](float x, float y) { return mapArea.position + Point(x, y) * scale; };

        Painter map;
        map.roundRect(mapArea.position - Point(4.f, 4.f), mapArea.size + Point(8.f, 8.f), 8.f, Yellow);
        map.rect(mapArea.position, mapArea.size, sf::Color(132, 176, 104), sf::Color(112, 160, 92));
        for (const auto& pond : buildCampusPonds())
            map.roundRect(at(pond.x, pond.y), Point(pond.width, pond.height) * scale, 8.f, sf::Color(96, 190, 214), sf::Color(58, 150, 190));
        const auto roads = buildCampusRoads();
        for (const auto& r : roads) map.rect(at(r.x, r.y) - Point(2.f, 2.f), Point(r.width, r.height) * scale + Point(4.f, 4.f), sf::Color(208, 176, 116));
        for (const auto& r : roads) map.rect(at(r.x, r.y), Point(r.width, r.height) * scale, sf::Color(66, 74, 86));
        for (const auto& b : buildCampusBuildings()) {
            const Point pos = at(b.x, b.y), size = Point(b.width, b.height) * scale;
            map.roundRect(pos + Point(2.f, 3.f), size, 3.f, faded(Night, 0.35f));
            map.roundRect(pos, size, 3.f, mixed(b.color, Cream, 0.12f), b.color);
        }
        // The straight line to go
        if (pickupSet && destSet) {
            const Point from = at(pickupX, pickupY), way = at(destX, destY) - from;
            const float length = way.length(), run = std::fmod(animTimer * 26.f, 18.f);
            for (float d = run; d + 9.f < length; d += 18.f)
                map.line(from + way * (d / length), from + way * ((d + 9.f) / length), 4.f, Yellow);
        }
        map.draw(target);

        // The places everybody knows
        static const struct { const char* name; float x, y; } places[] = {
            {"Library", 1197.f, 300.f}, {"CSE", 992.f, 775.f}, {"EEE", 1312.f, 1117.f}, {"Shaheed Minar", 1471.f, 1262.f},
            {"Ekushey Hall", 737.f, 1350.f}, {"Main Gate", 1790.f, 1350.f}, {"Medical", 805.f, 772.f}, {"KUET School", 1622.f, 257.f},
        };
        for (const auto& place : places) {
            const Point pos = at(place.x, place.y);
            const float width = textWidth(target, Face::Bold, place.name, 14.f) + 12.f;
            Painter tag;
            tag.roundRect(pos - Point(width / 2.f, 10.f), {width, 20.f}, 5.f, faded(Night, 0.82f));
            tag.draw(target);
            text(target, Face::Bold, place.name, 14.f, Cream, pos, Align::Centre);
        }

        Painter marks;
        const Point cursor = at(cursorX, cursorY);
        const float beat = 1.f + 0.12f * std::sin(animTimer * 4.f);
        marks.ring(cursor, 13.f * beat - 2.f, 13.f * beat + 2.f, Night);
        marks.ring(cursor, 13.f * beat - 1.f, 13.f * beat + 1.f, Cream);
        marks.disc(cursor, 3.f, Cream);
        auto pin = [&](Point foot, Icon icon, sf::Color colour) {
            marks.disc(foot, 5.f, Night);
            marks.triangle(foot + Point(-9.f, -18.f), foot + Point(9.f, -18.f), foot, Night, Night, Night);
            marks.disc(foot + Point(0.f, -28.f), 19.f, Night);
            marks.disc(foot + Point(0.f, -28.f), 16.5f, colour);
            Art::icon(marks, icon, foot + Point(0.f, -28.f), 21.f, Cream);
        };
        if (pickupSet) pin(at(pickupX, pickupY), Icon::Person, Green);
        if (destSet) pin(at(destX, destY), Icon::Pin, Red);
        marks.draw(target);
    }

    void CustomMissionScreen::render(sf::RenderTarget& target) {
        animTimer += FrameTime;
        if (warningTimer > 0.f) warningTimer -= FrameTime;

        const bool tall = isUpright(target);
        const Point ws = target.getView().getSize();
        const float width = tall ? 672.f : 1284.f, height = tall ? 914.f : 788.f;
        const float left = std::round((ws.x - width) / 2.f);
        const float top = std::max(HoodEdge, std::round((ws.y - height + HoodEdge) / 2.f));
        spots.clear();

        Art::backdrop(target, animTimer, width);
        Art::valance(target, animTimer);
        Art::plate(target, {left, top}, {width, height});

        button(target, spots, Back, {left + 32.f, top + 28.f}, {112.f, 48.f}, "Back", Style::Plain, "Esc");
        const sf::FloatRect sign = lettering(target, Phrase::OwnRoute, 36.f, {left + 168.f, top + 51.f}, Align::Left);
        const sf::FloatRect heading = title(target, "Custom ride", 27.f, {sign.position.x + sign.size.x + 22.f, top + 52.f}, Align::Left, Cream);
        if (!tall)
            text(target, Face::Text, "For practice: no TK is added", 16.f, Soft, {heading.position.x + heading.size.x + 26.f, top + 53.f});

        mapArea = {{left + 32.f, top + 96.f}, tall ? TallMap : WideMap};
        spots.add(Map, mapArea);
        drawMap(target);

        // The two steps, then what to do next or what went wrong
        const float inner = tall ? 296.f : 316.f;
        const Point steps = tall ? Point(left + 32.f, top + 570.f) : Point(left + 936.f, top + 92.f);
        auto step = [&](float y, Icon icon, sf::Color colour, const char* words, bool done, bool now) {
            inset(target, {steps.x, y}, {inner, 58.f}, now ? Yellow : sf::Color(66, 124, 138));
            Painter mark;
            mark.disc({steps.x + 32.f, y + 29.f}, 18.f, done ? colour : sf::Color(40, 84, 98));
            Art::icon(mark, icon, {steps.x + 32.f, y + 29.f}, 21.f, Cream);
            if (done) Art::icon(mark, Icon::Tick, {steps.x + inner - 30.f, y + 29.f}, 18.f, Yellow);
            mark.draw(target);
            text(target, Face::Bold, words, 18.f, done || now ? Cream : Soft, {steps.x + 64.f, y + 29.f});
        };
        step(steps.y, Icon::Person, Green, pickupSet ? "Pickup point set" : "1. Set the pickup point", pickupSet, !pickupSet);
        step(steps.y + 66.f, Icon::Pin, Red, destSet ? "Drop point set" : "2. Set the drop point", destSet, pickupSet && !destSet);
        const float dx = destX - pickupX, dy = destY - pickupY;
        const std::string hint = warningTimer > 0.f ? warning
                               : !pickupSet ? "Tap the map. The point moves to a road."
                               : !destSet ? "Tap the map, away from the pickup."
                               : std::to_string((int)std::sqrt(dx * dx + dy * dy)) + " m apart. Tap the map to move the drop.";
        text(target, warningTimer > 0.f ? Face::Bold : Face::Text, hint, fitting(target, Face::Text, hint, 16.f, inner),
             warningTimer > 0.f ? Warning : Soft, {steps.x + 2.f, steps.y + 146.f});

        // Fare and time with - and + buttons
        const Point dials = tall ? Point(left + 344.f, top + 566.f) : steps + Point(0.f, 172.f);
        auto stepper = [&](Button down, Button up, Icon icon, const std::string& label, const std::string& value, float y) {
            const Point size(64.f, 64.f);
            button(target, spots, down, {dials.x, y}, size, "-", Style::Plain);
            button(target, spots, up, {dials.x + inner - size.x, y}, size, "+", Style::Plain);
            const float middle = dials.x + inner / 2.f;
            text(target, Face::Bold, label, 15.f, Soft, {middle, y + 14.f}, Align::Centre);
            fact(target, icon, value, 24.f, Yellow, Cream, {middle, y + 41.f}, Align::Centre);
        };
        stepper(FareDown, FareUp, Icon::Coin, "Fare", taka(fare), dials.y);
        stepper(TimeDown, TimeUp, Icon::Clock, "Time limit", std::to_string((int)timeLimit) + " s", dials.y + 78.f);

        const bool ready = pickupSet && destSet;
        const Point go = tall ? Point(steps.x, top + 736.f) : dials + Point(0.f, 162.f);
        const float goWidth = tall ? width - 64.f : inner;
        button(target, spots, Start, go, {goWidth, 78.f}, "Start ride", ready ? Style::Primary : Style::Off, "Enter");
        button(target, spots, Reset, go + Point(0.f, 90.f), {goWidth, 54.f}, "Clear both points", pickupSet ? Style::Plain : Style::Off);

        if (showKeys && !tall) {
            const char* keys[][2] = {{"W A S D", "move the marker"}, {"Space", "set a point"}, {"-  +", "fare"}, {"[  ]", "time"}};
            float y = go.y + 172.f;
            for (const auto& k : keys) {
                text(target, Face::Bold, k[0], 16.f, Yellow, {steps.x + 2.f, y});
                text(target, Face::Text, k[1], 16.f, Soft, {steps.x + 106.f, y});
                y += 24.f;
            }
        }
    }
}
