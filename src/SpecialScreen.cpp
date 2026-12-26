// How the special rides look in the menus: a painted card for each, their page,
// and their button on the dashboard. What the buttons do is in Auth.cpp.
#include "../include/Auth.h"
#include "../include/RickshawModel.h"
#include "../include/SpecialMissions.h"
#include <algorithm>
#include <cmath>

namespace KUET {

    using namespace Enamel;
    using namespace Ui;
    using Art::Icon;
    using Point = sf::Vector2f;

    namespace {

        Phrase phraseOf(int ride) { return (Phrase)((int)Phrase::SpecialRide1 + ride); }

        // A rickshaw at a point of the menu, `scale` times as large as in the game
        void drawRide(sf::RenderTarget& target, RickshawPose pose, Point at, float scale) {
            const sf::View menu = target.getView();
            sf::View close = menu;
            close.setSize(menu.getSize() / scale);
            close.setCenter((menu.getCenter() - at) / scale);
            target.setView(close);
            drawRickshaw(target, pose);
            target.setView(menu);
        }

        // The picture on a card. Everything stays inside the area.
        void scene(sf::RenderTarget& target, SpecialRide ride, Point pos, Point size, int paintIndex, float time) {
            const float w = size.x, h = size.y, road = h * 0.74f;
            auto p = [&](float x, float y) { return pos + Point(x * w, y * h); };
            Painter back;
            auto sky = [&](sf::Color top, sf::Color bottom) { back.rect(pos, size, top, bottom); };
            auto tar = [&](sf::Color colour) {
                back.rect({pos.x, pos.y + road - h * 0.10f}, {w, h * 0.36f}, colour, mixed(colour, Night, 0.3f));
                for (float x = 0.04f; x < 0.95f; x += 0.16f) back.rect(p(x, 0.86f), {w * 0.08f, 2.5f}, faded(Yellow, 0.8f));
            };
            auto house = [&](float x, float y, float width, sf::Color wall, sf::Color window) {
                back.rect(p(x, y), {width * w, pos.y + road - h * 0.10f - p(x, y).y}, wall, mixed(wall, Night, 0.25f));
                back.rect(p(x, y) - Point(3.f, 5.f), {width * w + 6.f, 6.f}, mixed(wall, Night, 0.35f));
                const int columns = std::max(1, (int)(width * w / 17.f));
                for (int r = 0; r < 2; ++r)
                    for (int c = 0; c < columns; ++c) back.rect(p(x, y) + Point(7.f + c * 17.f, 8.f + r * 17.f), {8.f, 10.f}, window);
            };

            RickshawPose pose;
            pose.paint(paintIndex);
            pose.passenger = true;
            pose.wheelTurn = time * 9.f;
            pose.pedalTurn = time * 5.f;
            Point at = p(0.42f, 0.80f);
            const float scale = h / 118.f;
            switch (ride) {
                case SpecialRide::Exam: {
                    sky(sf::Color(255, 176, 84), sf::Color(255, 226, 160));
                    const Point clock = p(0.17f, 0.32f);
                    back.disc(clock, h * 0.25f, RedDeep);
                    back.disc(clock, h * 0.22f, Cream);
                    for (int i = 0; i < 12; ++i) {
                        const Point way(std::cos(i * 0.5236f), std::sin(i * 0.5236f));
                        back.line(clock + way * (h * 0.17f), clock + way * (h * 0.20f), 2.f, Night);
                    }
                    const float hand = -2.0944f + 0.45f * std::fmod(time * 0.25f, 1.f);
                    back.line(clock, clock + Point(std::cos(hand), std::sin(hand)) * (h * 0.17f), 3.f, Red);
                    back.line(clock, clock + Point(0.34f, -0.94f) * (h * 0.11f), 4.f, Night);
                    tar(sf::Color(70, 72, 80));
                    // The gate, half shut
                    const Point gate = p(0.80f, 0.66f);
                    back.rect(gate + Point(-w * 0.13f, -h * 0.40f), {w * 0.26f, h * 0.40f}, sf::Color(60, 36, 40));
                    const float shut = w * (0.045f + 0.03f * std::sin(time * 1.3f));
                    for (float x = 0.f; x < shut; x += 6.f) {
                        back.rect(gate + Point(-w * 0.13f + x, -h * 0.38f), {2.5f, h * 0.38f}, Sky);
                        back.rect(gate + Point(w * 0.13f - x - 2.5f, -h * 0.38f), {2.5f, h * 0.38f}, Sky);
                    }
                    for (float side : {-0.16f, 0.13f}) back.rect(gate + Point(side * w, -h * 0.46f), {w * 0.03f, h * 0.48f}, Cream, sf::Color(214, 186, 140));
                    back.rect(gate + Point(-w * 0.18f, -h * 0.56f), {w * 0.36f, h * 0.12f}, Red, RedDeep);
                    at = p(0.40f, 0.80f);
                    pose.effort = 1.f;
                    break;
                }
                case SpecialRide::Tea: {
                    sky(sf::Color(110, 186, 178), sf::Color(214, 228, 176));
                    house(0.04f, 0.26f, 0.22f, sf::Color(196, 126, 74), sf::Color(255, 236, 170));
                    tar(sf::Color(78, 76, 80));
                    const Point glass = p(0.80f, 0.52f);
                    const float lean = h * 0.05f * std::sin(time * 2.6f);
                    back.convex({glass + Point(-h * 0.21f, -h * 0.30f), glass + Point(h * 0.21f, -h * 0.30f), glass + Point(h * 0.15f, h * 0.32f), glass + Point(-h * 0.15f, h * 0.32f)}, faded(sf::Color::White, 0.6f));
                    back.convex({glass + Point(-h * 0.18f, -h * 0.17f + lean), glass + Point(h * 0.18f, -h * 0.17f - lean), glass + Point(h * 0.135f, h * 0.29f), glass + Point(-h * 0.135f, h * 0.29f)}, sf::Color(214, 124, 48), sf::Color(140, 62, 22));
                    for (int i = 0; i < 3; ++i) {
                        const Point foot = glass + Point((i - 1) * h * 0.10f, -h * 0.34f);
                        back.stroke(curve(foot, foot + Point(h * 0.07f * std::sin(time * 2.f + i), -h * 0.08f), foot + Point(h * 0.03f * std::cos(time * 2.f + i), -h * 0.17f), 8), 4.f, 1.f, faded(sf::Color::White, 0.8f));
                    }
                    at = p(0.36f, 0.80f);
                    break;
                }
                case SpecialRide::Rain:
                    sky(sf::Color(38, 58, 84), sf::Color(108, 134, 150));
                    house(0.66f, 0.24f, 0.26f, sf::Color(92, 104, 122), sf::Color(255, 226, 130));
                    for (float x : {0.12f, 0.30f, 0.52f, 0.78f}) back.ellipse(p(x * 0.9f + 0.04f, 0.14f), {w * 0.12f, h * 0.13f}, sf::Color(58, 74, 98), sf::Color(48, 64, 88));
                    if (std::fmod(time, 4.f) < 0.22f) back.stroke({p(0.2f, 0.16f), p(0.16f, 0.32f), p(0.21f, 0.34f), p(0.16f, 0.56f)}, 6.f, 2.f, sf::Color(255, 250, 214));
                    tar(sf::Color(52, 62, 76));
                    for (float x : {0.12f, 0.62f, 0.88f}) back.ellipse(p(x, 0.90f), {w * 0.09f, h * 0.06f}, sf::Color(170, 200, 218), sf::Color(98, 126, 148));
                    break;
                case SpecialRide::Race:
                    sky(sf::Color(236, 60, 96), sf::Color(255, 190, 90));
                    for (int i = 0; i < 9; ++i) {
                        // Rays that end at the edge of the picture
                        auto edge = [&](float a) {
                            const Point way(std::cos(a), std::sin(a));
                            return p(0.5f, 0.66f) + way * std::min(w * 0.5f / std::max(0.01f, std::abs(way.x)), h * 0.66f / std::max(0.01f, -way.y));
                        };
                        const float a = 3.3f + i * 0.33f;
                        back.triangle(p(0.5f, 0.66f), edge(a), edge(a + 0.17f), faded(Yellow, 0.7f), faded(Yellow, 0.1f), faded(Yellow, 0.1f));
                    }
                    tar(sf::Color(70, 66, 76));
                    for (int i = 0; i < 12; ++i) back.rect(p(0.87f, 0.64f) + Point((i % 2) * 7.f, i / 2 * h * 0.06f), {7.f, h * 0.06f}, (i / 2 + i) % 2 ? Night : sf::Color::White);
                    at = p(0.62f + 0.03f * std::sin(time * 1.7f), 0.86f);
                    pose.passenger = false;
                    pose.effort = 1.f;
                    break;
                case SpecialRide::Night: {
                    sky(sf::Color(8, 14, 44), sf::Color(26, 32, 74));
                    for (int i = 0; i < 26; ++i) {
                        const float twinkle = 0.45f + 0.45f * std::sin(time * 2.f + i * 1.9f);
                        back.disc(p(std::fmod(i * 0.618f, 1.f) * 0.96f + 0.02f, std::fmod(i * 0.755f, 1.f) * 0.44f + 0.03f), 1.6f, faded(sf::Color::White, twinkle));
                    }
                    back.disc(p(0.86f, 0.20f), h * 0.11f, sf::Color(255, 244, 206));
                    back.disc(p(0.83f, 0.17f), h * 0.10f, sf::Color(12, 18, 50));
                    house(0.05f, 0.30f, 0.20f, sf::Color(30, 34, 66), sf::Color(255, 206, 96));
                    house(0.62f, 0.34f, 0.17f, sf::Color(30, 34, 66), sf::Color(50, 56, 92));
                    tar(sf::Color(24, 28, 48));
                    back.triangle(p(0.50f, 0.74f), p(0.98f, 0.62f), p(0.98f, 0.98f), faded(sf::Color(255, 236, 160), 0.85f), faded(sf::Color(255, 236, 160), 0.08f), faded(sf::Color(255, 236, 160), 0.08f));
                    at = p(0.36f, 0.80f);
                    pose.lamp = 1.f;
                    break;
                }
                case SpecialRide::Vip: {
                    sky(sf::Color(44, 120, 190), sf::Color(196, 224, 226));
                    house(0.66f, 0.28f, 0.27f, sf::Color(232, 220, 196), sf::Color(66, 124, 160));
                    tar(sf::Color(80, 78, 84));
                    back.rect(p(0.f, 0.80f), {w, h * 0.12f}, Red, RedDeep);
                    back.rect(p(0.f, 0.79f), {w, 2.5f}, Yellow);
                    back.rect(p(0.f, 0.92f), {w, 2.5f}, Yellow);
                    const sf::Color cloth[] = {Red, Yellow, Green, Pink};
                    const auto rope = curve(p(0.f, 0.05f), p(0.5f, 0.30f), p(1.f, 0.05f), 16);
                    back.stroke(rope, 1.5f, 1.5f, Cream);
                    for (std::size_t i = 0; i < rope.size(); ++i)
                        back.triangle(rope[i] - Point(6.f, 0.f), rope[i] + Point(6.f, 0.f), rope[i] + Point(2.f * std::sin(time * 3.f + i), 13.f), cloth[i % 4], cloth[i % 4], mixed(cloth[i % 4], Night, 0.2f));
                    // The cap flies when the photo is taken
                    const Point cap = p(0.16f, 0.46f - 0.05f * std::abs(std::sin(time * 1.6f)));
                    back.convex({cap + Point(-h * 0.20f, 0.f), cap + Point(0.f, -h * 0.10f), cap + Point(h * 0.20f, 0.f), cap + Point(0.f, h * 0.10f)}, Night);
                    back.convex({cap + Point(-h * 0.10f, h * 0.06f), cap + Point(0.f, h * 0.10f), cap + Point(h * 0.10f, h * 0.06f), cap + Point(h * 0.10f, h * 0.15f), cap + Point(-h * 0.10f, h * 0.15f)}, sf::Color(20, 40, 58));
                    back.line(cap, cap + Point(h * 0.17f, h * 0.14f), 2.f, Yellow);
                    break;
                }
            }
            back.draw(target);

            if (ride == SpecialRide::Race) {
                RickshawPose rival = pose;
                rival.paint(paintIndex == 2 ? 1 : 2);
                rival.wheelTurn += 1.f;
                drawRide(target, rival, p(0.36f - 0.03f * std::sin(time * 1.7f), 0.72f), scale);
            }
            drawRide(target, pose, at + Point(0.f, std::sin(time * 9.f) * 0.7f), scale);
            if (ride == SpecialRide::Rain) {
                Painter rain;
                for (int i = 0; i < 46; ++i) {
                    const float y = std::fmod(std::fmod(i * 0.755f, 1.f) + time * 1.5f, 1.f), x = std::fmod(std::fmod(i * 0.618f, 1.f) + 1.f - y * 0.08f, 1.f);
                    rain.line(p(x, y * 0.86f), p(x, y * 0.86f) + Point(-0.018f * w, 0.12f * h), 1.4f, faded(sf::Color(220, 236, 248), 0.6f));
                }
                rain.draw(target);
            }
        }

        // A padlock on a chain; `fall` counts from when it comes off (below 0: still on)
        void padlock(sf::RenderTarget& target, Point pos, Point size, float fall) {
            const float t = std::max(0.f, fall), gone = std::clamp(t / 0.9f, 0.f, 1.f);
            if (gone >= 1.f) return;
            Painter paint;
            paint.rect(pos, size, faded(Night, 0.62f * (1.f - gone)));
            const Point c = pos + size / 2.f;
            if (fall < 0.f)
                for (float side : {-1.f, 1.f})
                    for (float d = 26.f; d < size.x / 2.f; d += 13.f) paint.ring(c + Point(side * d, side * d * -0.16f), 4.f, 7.f, sf::Color(150, 168, 176));
            paint.at.translate(c + Point(t * 40.f, 420.f * t * t - 90.f * t)).rotate(sf::radians(t * 3.f));
            paint.disc({}, 27.f, faded(Night, 0.9f * (1.f - gone)));
            Art::icon(paint, Icon::Lock, {}, 34.f, faded(Yellow, 1.f - gone * gone));
            paint.draw(target);
        }
    }

    // ===================== On the dashboard =====================

    void DashboardScreen::drawSpecialTile(sf::RenderTarget& target, Point pos, Point size) {
        const UserProfile& user = AuthManager::getCurrentUser();
        const bool open = user.hasSpecials(), tall = size.x > 500.f;
        const sf::FloatRect area(pos, size);
        spots.add(Specials, area);
        const bool hover = spots.contains(area);
        const float down = buttonFace(target, pos, size, open && user.getAllStars() == 0 ? Style::Primary : Style::Plain, hover, hover && spots.isPressed(Specials));
        const bool bright = open && user.getAllStars() == 0;       // new: waiting to be tried
        const sf::Color strong = Cream, quiet = bright ? Yellow : Soft;
        const float base = pos.y + down, x = pos.x + 112.f;

        Painter badge;
        const Point c(pos.x + 60.f, base + size.y / 2.f - 3.f);
        badge.flower(c, 40.f, 12, Red, Pink, RedDeep, animTimer * 0.25f);
        badge.disc(c, 23.f, Night);
        Art::icon(badge, open ? Icon::Star : Icon::Lock, c, 27.f, Yellow);
        badge.draw(target);

        const float middle = base + size.y / 2.f - 3.f;
        const sf::FloatRect painted = lettering(target, Phrase::Specials, 32.f, {x, middle - (tall ? 18.f : 27.f)}, Align::Left);
        if (tall) text(target, Face::Title, "Special rides", 22.f, strong, {painted.position.x + painted.size.x + 18.f, middle - 17.f});
        else text(target, Face::Title, "Special rides", 21.f, strong, {x, middle + 8.f});
        const int done = std::min(user.getUnlockedMission() - 1, 5);
        const std::string line = open ? (bright ? "6 new rides are open!" : std::to_string(user.getAllStars()) + " of 18 stars")
                                      : "Opens after all 5 missions: " + std::to_string(done) + " done";
        text(target, Face::Bold, line, 16.f, quiet, {x, middle + (tall ? 19.f : 36.f)});
        if (showKeys) text(target, Face::Bold, "S", 15.f, faded(strong, 0.7f), {pos.x + size.x - 24.f, base + 26.f}, Align::Centre);
    }

    // ===================== The page =====================

    sf::Vector2f SpecialScreen::neededSize(sf::Vector2u window) const {
        return window.y > window.x ? Point(660.f, 1176.f) : Point(1210.f, 716.f);
    }

    void SpecialScreen::render(sf::RenderTarget& target) {
        const Point ws = target.getView().getSize();
        const bool tall = ws.y > ws.x;
        const int columns = tall ? 2 : 3, rows = SpecialRideCount / columns;
        const float width = tall ? 632.f : 1180.f, height = tall ? 1112.f : 652.f;
        const float left = std::round((ws.x - width) / 2.f), top = std::max(52.f, std::round((ws.y - height + 50.f) / 2.f));
        const UserProfile& user = AuthManager::getCurrentUser();
        const bool open = user.hasSpecials(), opening = isOpening();
        spots.clear();

        Art::backdrop(target, animTimer, width);
        Art::valance(target, animTimer);

        // The right end stays free: the web version has its own buttons there
        const float headHeight = tall ? 128.f : 80.f, line = top + 40.f;
        Art::plate(target, {left, top}, {width, headHeight});
        button(target, spots, Back, {left + 24.f, line - 22.f}, {116.f, 44.f}, "Back", Style::Plain, tall ? "" : "Esc");
        const sf::FloatRect painted = lettering(target, Phrase::Specials, 38.f, {left + 162.f, line}, Align::Left);
        title(target, "Special rides", 25.f, {painted.position.x + painted.size.x + 22.f, line + 1.f}, Align::Left, Cream);
        const Point side = tall ? Point(left + 34.f, top + 92.f) : Point(left + 600.f, line);
        if (open) {
            const sf::FloatRect stars = fact(target, Icon::Star, std::to_string(user.getAllStars()) + " of 18 stars", 19.f, Yellow, Cream, side);
            if (tall) text(target, Face::Text, "Each ride plays by its own rules", 16.f, Soft, {stars.position.x + stars.size.x + 26.f, side.y});
        } else {
            const std::string words = "Finish all 5 missions to open these. " + std::to_string(std::min(user.getUnlockedMission() - 1, 5)) + " of 5 done.";
            fact(target, Icon::Lock, words, 16.f, Yellow, noticeTimer > 0.f ? Warning : Cream, side);
        }

        const float gap = 12.f, gridTop = top + headHeight + gap;
        const Point card((width - gap * (columns - 1)) / columns, (height - headHeight - gap * rows) / rows);
        const Point pictureSize(card.x - 24.f, tall ? 118.f : 124.f);
        for (int i = 0; i < SpecialRideCount; ++i) {
            const SpecialRide ride = (SpecialRide)i;
            const SpecialInfo& info = specialInfo(ride);
            const Point pos(left + (i % columns) * (card.x + gap), gridTop + (i / columns) * (card.y + gap));
            const sf::FloatRect area(pos, card);
            spots.add(Ride1 + i, area);
            const bool hover = spots.contains(area);
            const float down = buttonFace(target, pos, card, Style::Plain, hover, hover && spots.isPressed(Ride1 + i));
            const Point corner = pos + Point(12.f, 12.f + down);
            scene(target, ride, corner, pictureSize, user.getPaintIndex(), animTimer + i * 0.7f);
            Painter frame;
            frame.roundFrame(corner - Point(1.5f, 1.5f), pictureSize + Point(3.f, 3.f), 5.f, 3.f, hover ? Yellow : Gold);
            frame.draw(target);
            const float fall = open ? (opening ? animTimer - 0.6f - 0.22f * i : 9.f) : -1.f;
            padlock(target, corner, pictureSize, fall);

            const float x = corner.x + 4.f, y = corner.y + pictureSize.y;
            // This one has signs above and below its letters, so they come out smaller
            const float letters = (ride == SpecialRide::Rain ? 39.f : 29.f) * (tall ? 0.9f : 1.f);
            lettering(target, phraseOf(i), letters, {x, y + 26.f}, Align::Left);
            stars(target, user.getStars(ride), {pos.x + card.x - 52.f, y + 26.f}, 21.f);
            const float room = card.x - 34.f;
            text(target, Face::Bold, info.name, 18.f, open ? Cream : Soft, {x, y + 57.f});
            const float pitch = std::min(15.f, 15.f * room / textWidth(target, Face::Text, info.pitch, 15.f));
            text(target, Face::Text, info.pitch, pitch, Soft, {x, y + 80.f});
            const float foot = pos.y + card.y - 26.f + down;
            const sf::FloatRect fare = fact(target, Icon::Coin, std::to_string(info.fare) + " TK", 16.f, Yellow, open ? Yellow : Soft, {x, foot});
            fact(target, Icon::Clock, std::to_string(info.seconds) + " s", 16.f, Sky, open ? Cream : Soft, {fare.position.x + fare.size.x + 16.f, foot});
            const std::string action = open ? (showKeys ? "Ride  " + std::to_string(i + 1) : "Ride") : "Locked";
            text(target, Face::Bold, action, 17.f, open ? Yellow : Soft, {pos.x + card.x - 18.f, foot}, Align::Right);
        }
        if (opening && animTimer > 1.6f && animTimer < 9.f) Art::petalRain(target, animTimer - 1.6f);
    }
}
