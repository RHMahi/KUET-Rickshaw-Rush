#include "../include/Hud.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace KUET {
namespace Hud {

    using namespace Enamel;
    using namespace Ui;
    using Art::Icon;
    using Point = sf::Vector2f;

    namespace {
        const Point PanelSize(452.f, 176.f);

        // Shows `needed` units of room, and returns the middle of the view
        Point open(sf::RenderTarget& target, PlayingScreen& screen, Point needed, float zoom) {
            const sf::View view = zoomView(target.getDefaultView().getSize(), needed, zoom);
            target.setView(view);
            screen.setPanelView(view);
            return view.getCenter();
        }

        void panelButton(sf::RenderTarget& target, PlayingScreen& screen, PanelButton id, Point middle, float width,
                         const char* label, Style style, const char* key) {
            button(target, screen.panelButtons(), static_cast<int>(id), middle - Point(width / 2.f, 27.f), {width, 54.f}, label, style, key);
        }

        // Green while there is plenty, red when it runs out
        sf::Color levelColour(float share) { return share > 0.5f ? Green : share > 0.25f ? Yellow : Red; }

        void gauge(sf::RenderTarget& target, Icon icon, const char* label, float share, Point pos, float width) {
            const sf::Color colour = levelColour(share);
            fact(target, icon, label, 15.f, mixed(colour, Cream, 0.25f), Cream, {pos.x, pos.y}, Align::Left);
            text(target, Face::Bold, std::to_string((int)(share * 100.f)) + "%", 15.f, mixed(colour, Cream, 0.45f), {pos.x + width, pos.y}, Align::Right);
            bar(target, {pos.x, pos.y + 12.f}, {width, 13.f}, share, colour);
        }
        void meterGauge(sf::RenderTarget& target, const RideMeter& meter, Point pos, float width) {
            const sf::Color colour = levelColour(meter.share);
            fact(target, meter.icon, meter.label, 15.f, mixed(colour, Cream, 0.25f), Cream, pos, Align::Left);
            text(target, Face::Bold, meter.value, 15.f, mixed(colour, Cream, 0.45f), {pos.x + width, pos.y}, Align::Right);
            bar(target, {pos.x, pos.y + 12.f}, {width, 13.f}, meter.share, colour);
        }

        // The size, up to `size`, at which the words fit
        float fitting(const sf::RenderTarget& target, Face face, const std::string& words, float size, float width) {
            return std::min(size, size * width / std::max(1.f, textWidth(target, face, words, size)));
        }

        void panel(sf::RenderTarget& target, const RideStatus& ride, float time) {
            const Point pos(14.f, 14.f);
            Painter paint;
            paint.roundRect(pos + Point(2.f, 4.f), PanelSize, 14.f, faded(Night, 0.4f));
            paint.roundRect(pos, PanelSize, 14.f, faded(Plate, 0.95f), faded(PlateDeep, 0.95f));
            paint.roundRect(pos, {PanelSize.x, 38.f}, 14.f, Red, sf::Color(184, 20, 40));
            paint.rect(pos + Point(0.f, 24.f), {PanelSize.x, 14.f}, sf::Color(198, 24, 41), sf::Color(184, 20, 40));
            for (int i = 0; i * 18.f < PanelSize.x - 26.f; ++i)      // a row of petals under the red band
                paint.petal(pos + Point(17.f + i * 18.f, 38.f), 1.5708f, 8.f, 13.f, Yellow, Gold);
            paint.rect(pos + Point(0.f, 36.5f), {PanelSize.x, 2.5f}, Yellow);
            paint.roundFrame(pos, PanelSize, 14.f, 2.f, Yellow);

            // The clock runs from the pickup
            const Point clock = pos + Point(PanelSize.x - 56.f, 84.f);
            const float share = std::clamp(ride.timeLeft / std::max(1.f, ride.timeLimit), 0.f, 1.f);
            const bool running = ride.aboard || ride.running, hurry = running && ride.timeLeft <= 10.f;
            const sf::Color hand = hurry ? Red : running ? Yellow : sf::Color(66, 124, 138);
            const float beat = hurry ? 1.5f * std::abs(std::sin(time * 6.f)) : 0.f;
            paint.disc(clock, 37.f + beat, sf::Color(4, 28, 40));
            paint.ring(clock, 29.f, 35.f + beat, sf::Color(26, 72, 88));
            if (share > 0.f) paint.ring(clock, 29.f, 35.f + beat, hand, -1.5708f, -1.5708f + 6.2832f * share);
            paint.draw(target);
            text(target, Face::Title, std::to_string((int)std::ceil(ride.timeLeft)), 25.f, hurry ? Warning : Cream, clock - Point(0.f, 2.f), Align::Centre);
            text(target, Face::Bold, "sec", 12.f, Soft, clock + Point(0.f, 17.f), Align::Centre);

            text(target, Face::Title, ride.heading, 18.f, Cream, pos + Point(16.f, 19.f));
            text(target, Face::Bold, ride.corner.empty() ? "Score " + std::to_string(ride.score) : ride.corner, 16.f, Yellow, pos + Point(PanelSize.x - 16.f, 19.f), Align::Right);

            // What to do now
            const float room = PanelSize.x - 136.f;
            const std::string task = !ride.task.empty() ? ride.task
                                   : ride.aboard ? "Take them to " + ride.destination : "Pick up " + ride.passenger;
            const float letters = fitting(target, Face::Bold, task, 20.f, room - 28.f);
            fact(target, ride.aboard ? Icon::Pin : Icon::Person, task, letters, Yellow, Cream, pos + Point(16.f, 66.f));
            if (ride.noFuel) {
                text(target, Face::Bold, showKeys ? "Tank empty! Press R to repair" : "Tank empty! Tap Repair", 16.f, Warning, pos + Point(16.f, 93.f));
            } else if (ride.waiting) {
                text(target, Face::Text, showKeys ? "Stop beside them and press Space" : "Stop beside them and tap Pick up", 15.f, Soft, pos + Point(16.f, 93.f));
            } else if (ride.meter) {
                // The gauge below says how it is going
            } else if (ride.rules.empty()) {
                fact(target, Icon::Coin, std::to_string(ride.fare) + " TK if you arrive in time", 15.f, Yellow, Soft, pos + Point(16.f, 93.f), Align::Left, Face::Text);
            }
            float x = pos.x + 16.f;
            if (ride.aboard)
                for (const Rule& rule : ride.rules)
                    x += fact(target, rule.icon, rule.words, 14.f, rule.broken ? Red : Pink, rule.broken ? Warning : Cream, {x, pos.y + 93.f}).size.x + 12.f;

            const float half = (PanelSize.x - 48.f) / 2.f;
            gauge(target, Icon::Drop, "Fuel", ride.fuel, pos + Point(16.f, 134.f), half);
            if (ride.meter) meterGauge(target, *ride.meter, pos + Point(32.f + half, 134.f), half);
            else gauge(target, Icon::Shield, "Body", ride.body, pos + Point(32.f + half, 134.f), half);
        }

        // The glass on the seat, large enough to drive by
        void teaGlass(sf::RenderTarget& target, sf::Vector2f swing, float tea, float time) {
            const Point pos(14.f, PanelSize.y + 26.f), size(118.f, 150.f), c = pos + Point(size.x / 2.f, 78.f);
            const float reach = std::min(1.3f, swing.length()), lean = std::clamp(swing.x, -1.3f, 1.3f) * 22.f, danger = std::clamp((reach - 0.55f) / 0.45f, 0.f, 1.f);
            Painter paint;
            paint.roundRect(pos, size, 14.f, faded(Plate, 0.93f), faded(PlateDeep, 0.93f));
            paint.roundFrame(pos, size, 14.f, 2.f + 1.5f * danger, mixed(Yellow, Red, danger));
            const float top = 44.f - 78.f * tea;
            auto side = [&](float y) { return 26.f + (44.f - y) * 0.10f; };      // the glass is wider at the rim
            paint.convex({c + Point(-side(-46.f) - 3.f, -46.f), c + Point(side(-46.f) + 3.f, -46.f), c + Point(29.f, 48.f), c + Point(-29.f, 48.f)}, faded(sf::Color::White, 0.25f));
            const float left = std::clamp(top + lean, -46.f, 43.f), right = std::clamp(top - lean, -46.f, 43.f);
            paint.convex({c + Point(-side(left), left), c + Point(side(right), right), c + Point(26.f, 44.f), c + Point(-26.f, 44.f)}, sf::Color(206, 118, 46), sf::Color(140, 62, 22));
            paint.line(c + Point(-side(left), left), c + Point(side(right), right), 4.f, sf::Color(242, 188, 120));
            paint.line(c + Point(-side(-40.f) + 6.f, -38.f), c + Point(-20.f, 38.f), 4.f, faded(sf::Color::White, 0.35f));
            for (int i = 0; i < 4; ++i) {       // steam, or drops when it goes over the rim
                const float t = std::fmod(time * 0.6f + i * 0.25f, 1.f);
                if (danger < 0.9f) paint.disc(c + Point(12.f * std::sin(time * 1.5f + i * 1.8f), -50.f - 20.f * t), 3.f + 5.f * t, faded(sf::Color::White, 0.32f * (1.f - t)), faded(sf::Color::White, 0.f));
                else paint.disc(c + Point((swing.x > 0.f ? -1.f : 1.f) * (34.f + 14.f * t), -44.f + 60.f * t * t), 4.f, sf::Color(206, 118, 46));
            }
            paint.draw(target);
            text(target, Face::Bold, danger > 0.9f ? "Spilling!" : danger > 0.f ? "Careful" : "Steady", 14.f, danger > 0.f ? Warning : Soft, pos + Point(size.x / 2.f, 137.f), Align::Centre);
        }

        // Someone talking, in a bubble over their head
        void bubble(sf::RenderTarget& target, const std::string& words, Point speaker) {
            const Point ws = target.getView().getSize();
            const float size = 17.f, width = textWidth(target, Face::Bold, words, size) + 34.f, height = 40.f;
            const Point tip(std::clamp(speaker.x, 40.f, ws.x - 40.f), std::clamp(speaker.y - 58.f, PanelSize.y + 84.f, ws.y - 90.f));
            Point pos(std::clamp(tip.x - width * 0.4f, 12.f, std::max(12.f, ws.x - width - 12.f)), tip.y - 14.f - height);
            Painter paint;
            paint.roundRect(pos - Point(2.5f, 2.5f), {width + 5.f, height + 5.f}, 16.f, Night);
            paint.triangle(tip + Point(-13.f, -17.f), tip + Point(13.f, -17.f), tip + Point(0.f, 4.f), Night, Night, Night);
            paint.roundRect(pos, {width, height}, 14.f, Cream);
            paint.triangle(tip + Point(-9.f, -16.f), tip + Point(9.f, -16.f), tip, Cream, Cream, Cream);
            paint.draw(target);
            text(target, Face::Bold, words, size, Night, pos + Point(17.f, height / 2.f));
        }

        // Points to the next stop: on it while it is in sight, else at the edge of the screen
        void pointer(sf::RenderTarget& target, const RideStatus& ride, Point stop, float time) {
            const Point ws = target.getView().getSize(), centre = ws / 2.f;
            const float margin = 70.f, inset = ride.aboard ? margin : 10.f;    // a passenger is easy to see right up to the edge
            const std::string away = std::to_string((int)ride.distance) + " m";
            auto label = [&](const std::string& words, Point at) {
                const float width = textWidth(target, Face::Bold, words, 16.f) + 22.f;
                at.x = std::clamp(at.x, width / 2.f + 6.f, ws.x - width / 2.f - 6.f);
                Painter tag;
                tag.roundRect(at - Point(width / 2.f, 13.f), {width, 26.f}, 8.f, faded(Night, 0.86f));
                tag.roundFrame(at - Point(width / 2.f, 13.f), {width, 26.f}, 8.f, 1.4f, Yellow);
                tag.draw(target);
                text(target, Face::Bold, words, 16.f, Cream, at, Align::Centre);
            };

            if (stop.x >= inset && stop.x <= ws.x - inset && stop.y >= inset && stop.y <= ws.y - inset) {
                if (!ride.aboard) return;       // the passenger's name and beacon already show the spot
                const float hop = std::abs(std::sin(time * 3.5f)) * 9.f;
                const Point head = stop - Point(0.f, 44.f + hop);
                Painter pin;
                pin.ellipse(stop, {17.f - hop * 0.5f, 7.f - hop * 0.2f}, faded(Night, 0.55f), faded(Night, 0.1f));
                pin.triangle(head + Point(-17.f, 9.f), head + Point(17.f, 9.f), head + Point(0.f, 42.f), Yellow, Yellow, Yellow);
                pin.disc(head, 22.f, Yellow);
                pin.disc(head, 18.f, Red);
                pin.flower(head, 15.f, 8, Cream, Yellow, Red, time * 0.6f);
                pin.draw(target);
                label(ride.stopWords, stop + Point(0.f, 24.f));
                return;
            }

            // Where the line from the middle leaves the safe part of the screen
            const Point way = stop - centre;
            const float reach = std::min((centre.x - margin) / std::max(0.001f, std::abs(way.x)),
                                         (centre.y - margin) / std::max(0.001f, std::abs(way.y)));
            Point edge = centre + way * reach;
            // Beside or below the panel in the top left corner, not on it
            const Point taken(PanelSize.x + 206.f, PanelSize.y + 70.f);
            if (edge.x < taken.x && edge.y < taken.y) {
                if (edge.x > margin + 1.f) edge.x = taken.x;
                else edge.y = taken.y;
            }
            if (ride.glass && edge.x < 250.f && edge.y < PanelSize.y + 230.f) edge.y = PanelSize.y + 230.f;
            const float push = 4.f * std::sin(time * 6.f);
            Painter arrow;
            arrow.at.translate(edge).rotate((stop - edge).angle()).translate({push, 0.f});
            auto shape = [&](float grow, sf::Color colour) {
                arrow.triangle({-10.f - grow, -20.f - grow * 1.6f}, {21.f + grow * 1.8f, 0.f}, {-10.f - grow, 20.f + grow * 1.6f}, colour, colour, colour);
                arrow.rect({-28.f - grow, -8.f - grow}, {20.f + grow, 16.f + 2.f * grow}, colour);
            };
            shape(4.f, Night);
            shape(1.5f, Red);
            shape(-1.5f, Yellow);
            arrow.draw(target);
            label((ride.aboard ? ride.destination : ride.passenger) + "  " + away,
                  edge + Point(0.f, edge.y > centre.y ? -40.f : 40.f));
        }

        void keyHints(sf::RenderTarget& target, bool ownWeather) {
            std::vector<std::array<const char*, 2>> hints = {{"WASD", "Drive"}, {"Shift", "Boost"}, {"Space", "Pick up"}, {"R", "Repair"},
                                                             {"P", "Pause"}, {"H", "Help"}};
            if (!ownWeather) hints.insert(hints.begin() + 4, {"U", "Day/night"});
            const float size = 15.f, gap = 18.f;
            float width = -gap;
            for (const auto& h : hints) width += textWidth(target, Face::Bold, h[0], size) + 7.f + textWidth(target, Face::Text, h[1], size) + gap;
            const Point ws = target.getView().getSize();
            float x = (ws.x - width) / 2.f;
            const float y = ws.y - 26.f;
            Painter strip;
            strip.roundRect({x - 18.f, y - 15.f}, {width + 36.f, 30.f}, 15.f, faded(Night, 0.72f));
            strip.draw(target);
            for (const auto& h : hints) {
                x += text(target, Face::Bold, h[0], size, Yellow, {x, y}).size.x + 7.f;
                x += text(target, Face::Text, h[1], size, Cream, {x, y}).size.x + gap;
            }
        }
    }

    void ride(sf::RenderTarget& target, PlayingScreen& screen, const RideStatus& status, float zoom, float time, bool pauseButton) {
        const Point window = target.getDefaultView().getSize();
        open(target, screen, {900.f, 480.f}, zoom);
        const Point view = target.getView().getSize();
        const float scale = view.x / window.x;
        if (status.hasStop) pointer(target, status, status.stop * scale, time);
        if (!status.words.empty()) bubble(target, status.words, status.speaker * scale);
        panel(target, status, time);
        if (status.glass) teaGlass(target, *status.glass, status.meter ? status.meter->share : 1.f, time);
        if (!status.banner.empty()) title(target, status.banner, status.banner.size() < 4 ? 110.f : 62.f, {view.x / 2.f, view.y * 0.7f}, Align::Centre, Yellow);
        if (pauseButton)
            button(target, screen.panelButtons(), static_cast<int>(PanelButton::Pause), {PanelSize.x + 28.f, 14.f}, {126.f, 48.f}, "Pause", Style::Plain, "P");
        if (showKeys) keyHints(target, status.meter.has_value());
    }

    void paused(sf::RenderTarget& target, PlayingScreen& screen, float zoom) {
        const Point c = open(target, screen, {560.f, 500.f}, zoom);
        veil(target, 0.66f);
        Art::plate(target, c - Point(250.f, 220.f), {500.f, 440.f});
        lettering(target, Phrase::ShortStop, 54.f, c - Point(0.f, 156.f));
        title(target, "Paused", 24.f, c - Point(0.f, 100.f), Align::Centre, Cream);
        panelButton(target, screen, PanelButton::Resume, c - Point(0.f, 44.f), 400.f, "Resume ride", Style::Primary, "P");
        panelButton(target, screen, PanelButton::Help, c + Point(0.f, 22.f), 400.f, "How to drive", Style::Plain, "H");
        panelButton(target, screen, PanelButton::Dashboard, c + Point(0.f, 88.f), 400.f, "Back to dashboard", Style::Plain, "B");
        panelButton(target, screen, PanelButton::Quit, c + Point(0.f, 154.f), 400.f, "Quit game", Style::Danger, "Q");
    }

    void help(sf::RenderTarget& target, PlayingScreen& screen, float zoom) {
        const Point c = open(target, screen, {740.f, 640.f}, zoom);
        veil(target, 0.7f);
        Art::plate(target, c - Point(350.f, 296.f), {700.f, 592.f});
        const sf::FloatRect sign = lettering(target, Phrase::HowToDrive, 44.f, c - Point(306.f, 232.f), Align::Left);
        title(target, "How to drive", 24.f, {sign.position.x + sign.size.x + 24.f, c.y - 231.f}, Align::Left, Cream);

        // First what a ride is about, then the keys
        const struct { Icon icon; sf::Color colour; const char* words; } steps[] = {
            {Icon::Person, Green, "Follow the yellow arrow to your passenger and stop beside them."},
            {Icon::Pin, Red, "Take them to the drop point before the clock runs out."},
            {Icon::Shield, Pink, "Some rides have rules, like no damage. They show under the task."},
        };
        float y = c.y - 178.f;
        for (const auto& step : steps) {
            fact(target, step.icon, step.words, 17.f, step.colour, Cream, {c.x - 306.f, y}, Align::Left, Face::Text);
            y += 30.f;
        }
        y += 12.f;
        const char* keys[][2] = {
            {"W A S D", "Drive (arrow keys work too)"}, {"Shift", "Boost: faster, but burns more fuel"},
            {"Space", "Pick up the passenger; dropping is automatic"}, {"R", "Repair: full fuel and body"},
            {"T", "Turbo, from mission 4 on and in custom rides"}, {"U", "Morning, afternoon or night"},
            {"P or Esc", "Pause"}, {"H", "Open or close this help"}, {"F12", "Save a screenshot"},
        };
        inset(target, {c.x - 310.f, y - 18.f}, {620.f, 9 * 30.f + 12.f}, sf::Color(66, 124, 138));
        for (const auto& key : keys) {
            text(target, Face::Bold, key[0], 17.f, Yellow, {c.x - 292.f, y + 4.f});
            text(target, Face::Text, key[1], 17.f, Cream, {c.x - 172.f, y + 4.f});
            y += 30.f;
        }
        panelButton(target, screen, PanelButton::CloseHelp, {c.x, c.y + 238.f}, 260.f, "Got it", Style::Primary, "H");
    }

    void briefing(sf::RenderTarget& target, PlayingScreen& screen, SpecialRide ride, int bestStars, float zoom, float time) {
        const Point c = open(target, screen, {680.f, 620.f}, zoom);
        const SpecialInfo& info = specialInfo(ride);
        veil(target, 0.55f);
        Art::plate(target, c - Point(320.f, 286.f), {640.f, 572.f});
        lettering(target, (Phrase)((int)Phrase::SpecialRide1 + (int)ride), (ride == SpecialRide::Rain ? 80.f : 62.f) + std::sin(time * 2.2f), c - Point(0.f, 210.f));
        title(target, info.name, 27.f, c - Point(0.f, 144.f), Align::Centre, Cream);
        text(target, Face::Text, info.pitch, 18.f, Soft, c - Point(0.f, 111.f), Align::Centre);

        fact(target, Icon::Coin, "Up to " + std::to_string(info.fare) + " TK", 19.f, Yellow, Yellow, c + Point(-150.f, -72.f), Align::Centre);
        fact(target, Icon::Clock, std::to_string(info.seconds) + " s", 19.f, Sky, Cream, c + Point(20.f, -72.f), Align::Centre);
        stars(target, bestStars, c + Point(160.f, -73.f), 24.f);

        inset(target, c - Point(276.f, 42.f), {552.f, 172.f}, sf::Color(66, 124, 138));
        float y = c.y - 14.f;
        for (const auto& tip : info.tips) {
            fact(target, tip.icon, tip.words, fitting(target, Face::Bold, tip.words, 18.f, 490.f), Yellow, Cream, {c.x - 254.f, y});
            y += 38.f;
        }
        fact(target, Icon::Star, info.stars, fitting(target, Face::Bold, info.stars, 17.f, 490.f), Yellow, Yellow, {c.x - 254.f, y});

        const Point row = c + Point(0.f, 192.f);
        panelButton(target, screen, PanelButton::Specials, row - Point(150.f, 0.f), 220.f, "Other rides", Style::Plain, "Esc");
        panelButton(target, screen, PanelButton::StartRide, row + Point(120.f, 0.f), 290.f, "Start the ride", Style::Primary, "Enter");
    }

    void result(sf::RenderTarget& target, PlayingScreen& screen, const SpecialResult& ride, float zoom, float time) {
        const Point c = open(target, screen, {700.f, 520.f}, zoom);
        const SpecialInfo& info = specialInfo(ride.ride);
        veil(target, 0.62f);
        if (ride.done) Art::petalRain(target, time);
        Art::plate(target, c - Point(320.f, 236.f), {640.f, 472.f});
        lettering(target, ride.done ? Phrase::WellDone : Phrase::OhNo, 62.f, c - Point(0.f, 166.f));
        title(target, info.name, 25.f, c - Point(0.f, 104.f), Align::Centre, Cream);

        if (ride.done) {
            // One star after the other drops into its place
            Painter paint;
            for (int i = 0; i < 3; ++i) {
                const Point at = c + Point((i - 1) * 84.f, i == 1 ? -44.f : -36.f);
                const float t = std::clamp((time - 0.25f - 0.3f * i) / 0.25f, 0.f, 1.f), size = i == 1 ? 74.f : 64.f;
                Art::icon(paint, Icon::Star, at, size, sf::Color(28, 66, 82));
                if (i < ride.stars && t > 0.f) Art::icon(paint, Icon::Star, at, size * (2.f - t), faded(Yellow, t));
            }
            paint.draw(target);
            inset(target, c + Point(-236.f, 14.f), {472.f, 72.f}, sf::Color(66, 124, 138));
            const std::string pay = "+" + std::to_string(ride.fare) + " TK";
            fact(target, Icon::Coin, pay, 23.f, Yellow, Cream, c + Point(-118.f, 38.f), Align::Centre);
            text(target, Face::Text, "fare", 15.f, Soft, c + Point(-118.f, 68.f), Align::Centre);
            fact(target, Icon::Clock, std::to_string((int)std::lround(ride.seconds)) + " s", 23.f, Sky, Cream, c + Point(118.f, 38.f), Align::Centre);
            text(target, Face::Text, "ride time", 15.f, Soft, c + Point(118.f, 68.f), Align::Centre);
            const std::string line = ride.stars == 3 ? (ride.record ? "Perfect ride! That's all three stars." : "Perfect ride, once more!") : info.stars;
            text(target, Face::Bold, line, fitting(target, Face::Bold, line, 17.f, 560.f), ride.stars == 3 ? Yellow : Soft, c + Point(0.f, 112.f), Align::Centre);
        } else {
            text(target, Face::Bold, ride.reason, fitting(target, Face::Bold, ride.reason, 22.f, 560.f), Warning, c - Point(0.f, 44.f), Align::Centre);
            inset(target, c + Point(-276.f, -14.f), {552.f, 118.f}, sf::Color(66, 124, 138));
            float y = c.y + 10.f;
            for (const auto& tip : info.tips) {
                fact(target, tip.icon, tip.words, fitting(target, Face::Bold, tip.words, 17.f, 490.f), Yellow, Cream, {c.x - 254.f, y});
                y += 34.f;
            }
        }
        const Point row = c + Point(0.f, 166.f);
        panelButton(target, screen, PanelButton::Retry, row - Point(196.f, 0.f), 184.f, ride.done ? "Again" : "Try again", ride.done ? Style::Plain : Style::Primary, "R");
        panelButton(target, screen, PanelButton::Specials, row, 192.f, "Other rides", ride.done ? Style::Primary : Style::Plain, "Enter");
        panelButton(target, screen, PanelButton::Dashboard, row + Point(196.f, 0.f), 184.f, "Dashboard", Style::Plain, "Esc");
    }

    void result(sf::RenderTarget& target, PlayingScreen& screen, const RideResult& ride, float zoom, float time) {
        const Point c = open(target, screen, {640.f, 480.f}, zoom);
        const bool good = ride.done;
        veil(target, 0.62f);
        if (good) Art::petalRain(target, time);

        Art::plate(target, c - Point(290.f, 212.f), {580.f, 424.f});
        lettering(target, good ? Phrase::WellDone : Phrase::OhNo, 62.f, c - Point(0.f, 140.f));
        title(target, ride.opensSpecials ? "All 5 rides done!" : ride.done ? "Passenger dropped" : "Ride failed", 25.f, c - Point(0.f, 78.f), Align::Centre, Cream);

        if (ride.done) {
            inset(target, c - Point(236.f, 50.f), {472.f, 82.f}, sf::Color(66, 124, 138));
            const struct { Icon icon; sf::Color colour; std::string value; const char* label; } facts[] = {
                {Icon::Coin, Yellow, ride.custom ? "Practice" : "+" + std::to_string(ride.fare) + " TK", ride.custom ? "no TK added" : "fare"},
                {Icon::Clock, Sky, std::to_string((int)std::lround(ride.seconds)) + " s", "ride time"},
                {Icon::Cup, Pink, std::to_string(ride.score), "score"},
            };
            for (int i = 0; i < 3; ++i) {
                const float x = c.x + (i - 1) * 154.f;
                fact(target, facts[i].icon, facts[i].value, 23.f, facts[i].colour, Cream, {x, c.y - 23.f}, Align::Centre);
                text(target, Face::Text, facts[i].label, 15.f, Soft, {x, c.y + 9.f}, Align::Centre);
            }
        } else {
            text(target, Face::Bold, ride.reason, 21.f, Warning, c - Point(0.f, 28.f), Align::Centre);
            text(target, Face::Text, ride.canRetry ? "Try again: you start with full fuel and body." : "", 17.f, Soft, c + Point(0.f, 4.f), Align::Centre);
        }
        const std::string line = ride.custom ? "" : ride.opensSpecials ? "Every stop on campus is yours. Six special rides are open now!"
                               : ride.done ? "Next: " + ride.next : std::to_string(ride.finished) + " of 5 missions finished";
        text(target, Face::Text, line, 17.f, Cream, c + Point(0.f, 60.f), Align::Centre);

        const bool next = ride.done && !ride.next.empty();
        const Point row = c + Point(0.f, 134.f);
        if (ride.opensSpecials) {
            panelButton(target, screen, PanelButton::Specials, row - Point(124.f, 0.f), 232.f, "Special rides", Style::Primary, "Enter");
            panelButton(target, screen, PanelButton::Dashboard, row + Point(124.f, 0.f), 232.f, "Dashboard", Style::Plain, "Esc");
        } else if (next || (!ride.done && ride.canRetry)) {
            panelButton(target, screen, next ? PanelButton::Next : PanelButton::Retry, row - Point(124.f, 0.f), 232.f,
                        next ? "Next ride" : "Try again", Style::Primary, next ? "Enter" : "R");
            panelButton(target, screen, PanelButton::Dashboard, row + Point(124.f, 0.f), 232.f, "Dashboard", Style::Plain, "Esc");
        } else {
            panelButton(target, screen, PanelButton::Dashboard, row, 300.f, "Dashboard", Style::Primary, "Esc");
        }
    }
}
}
