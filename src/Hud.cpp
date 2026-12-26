#include "../include/Hud.h"
#include <algorithm>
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
            const bool hurry = ride.aboard && ride.timeLeft <= 10.f;
            const sf::Color hand = hurry ? Red : ride.aboard ? Yellow : sf::Color(66, 124, 138);
            const float beat = hurry ? 1.5f * std::abs(std::sin(time * 6.f)) : 0.f;
            paint.disc(clock, 37.f + beat, sf::Color(4, 28, 40));
            paint.ring(clock, 29.f, 35.f + beat, sf::Color(26, 72, 88));
            if (share > 0.f) paint.ring(clock, 29.f, 35.f + beat, hand, -1.5708f, -1.5708f + 6.2832f * share);
            paint.draw(target);
            text(target, Face::Title, std::to_string((int)std::ceil(ride.timeLeft)), 25.f, hurry ? Warning : Cream, clock - Point(0.f, 2.f), Align::Centre);
            text(target, Face::Bold, "sec", 12.f, Soft, clock + Point(0.f, 17.f), Align::Centre);

            text(target, Face::Title, ride.heading, 18.f, Cream, pos + Point(16.f, 19.f));
            text(target, Face::Bold, "Score " + std::to_string(ride.score), 16.f, Yellow, pos + Point(PanelSize.x - 16.f, 19.f), Align::Right);

            // What to do now
            const float room = PanelSize.x - 136.f;
            const std::string task = ride.aboard ? "Take them to " + ride.destination : "Pick up " + ride.passenger;
            const float letters = std::min(20.f, 20.f * (room - 28.f) / textWidth(target, Face::Bold, task, 20.f));
            fact(target, ride.aboard ? Icon::Pin : Icon::Person, task, letters, Yellow, Cream, pos + Point(16.f, 66.f));
            if (!ride.aboard) {
                text(target, Face::Text, showKeys ? "Stop beside them and press Space" : "Stop beside them and tap Pick up", 15.f, Soft, pos + Point(16.f, 93.f));
            } else if (ride.rules.empty()) {
                fact(target, Icon::Coin, std::to_string(ride.fare) + " TK if you arrive in time", 15.f, Yellow, Soft, pos + Point(16.f, 93.f), Align::Left, Face::Text);
            }
            float x = pos.x + 16.f;
            if (ride.aboard)
                for (const Rule& rule : ride.rules)
                    x += fact(target, rule.icon, rule.words, 14.f, rule.broken ? Red : Pink, rule.broken ? Warning : Cream, {x, pos.y + 93.f}).size.x + 12.f;

            const float half = (PanelSize.x - 48.f) / 2.f;
            gauge(target, Icon::Drop, "Fuel", ride.fuel, pos + Point(16.f, 134.f), half);
            gauge(target, Icon::Shield, "Body", ride.body, pos + Point(32.f + half, 134.f), half);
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
                label("Drop here", stop + Point(0.f, 24.f));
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

        void keyHints(sf::RenderTarget& target) {
            static const char* hints[][2] = {{"WASD", "Drive"}, {"Shift", "Boost"}, {"Space", "Pick up"}, {"R", "Repair"},
                                             {"U", "Day/night"}, {"P", "Pause"}, {"H", "Help"}};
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
        pointer(target, status, status.stop * (view.x / window.x), time);
        panel(target, status, time);
        if (pauseButton)
            button(target, screen.panelButtons(), static_cast<int>(PanelButton::Pause), {PanelSize.x + 28.f, 14.f}, {126.f, 48.f}, "Pause", Style::Plain, "P");
        if (showKeys) keyHints(target);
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

    void result(sf::RenderTarget& target, PlayingScreen& screen, const RideResult& ride, float zoom, float time) {
        const Point c = open(target, screen, {640.f, 480.f}, zoom);
        const bool allDone = !ride.custom && ride.finished >= 5;
        const bool good = ride.done || allDone;
        veil(target, 0.62f);
        if (good) Art::petalRain(target, time);

        Art::plate(target, c - Point(290.f, 212.f), {580.f, 424.f});
        lettering(target, good ? Phrase::WellDone : Phrase::OhNo, 62.f, c - Point(0.f, 140.f));
        title(target, allDone ? "All 5 rides done!" : ride.done ? "Passenger dropped" : "Ride failed", 25.f, c - Point(0.f, 78.f), Align::Centre, Cream);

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
        } else if (!good) {
            text(target, Face::Bold, ride.reason, 21.f, Warning, c - Point(0.f, 28.f), Align::Centre);
            text(target, Face::Text, ride.canRetry ? "Try again: you start with full fuel and body." : "", 17.f, Soft, c + Point(0.f, 4.f), Align::Centre);
        }
        const std::string line = ride.custom ? "" : allDone ? "Every stop on campus is yours. Score " + std::to_string(ride.score) + "."
                               : ride.done ? "Next: " + ride.next : std::to_string(ride.finished) + " of 5 missions finished";
        text(target, Face::Text, line, 17.f, Cream, c + Point(0.f, good && !ride.done ? -16.f : 60.f), Align::Centre);

        const bool next = ride.done && !ride.next.empty();
        const Point row = c + Point(0.f, 134.f);
        if (next || (!ride.done && ride.canRetry)) {
            panelButton(target, screen, next ? PanelButton::Next : PanelButton::Retry, row - Point(124.f, 0.f), 232.f,
                        next ? "Next ride" : "Try again", Style::Primary, next ? "Enter" : "R");
            panelButton(target, screen, PanelButton::Dashboard, row + Point(124.f, 0.f), 232.f, "Dashboard", Style::Plain, "Esc");
        } else {
            panelButton(target, screen, PanelButton::Dashboard, row, 300.f, "Dashboard", Style::Primary, "Esc");
        }
    }
}
}
