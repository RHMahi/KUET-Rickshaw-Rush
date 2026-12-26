#include "../include/Scenery.h"
#include "../include/Ui.h"
#include <algorithm>
#include <cmath>

namespace KUET {
namespace Scenery {

    using namespace Enamel;
    using Point = sf::Vector2f;
    using Kind = CampusHazard::Kind;
    using Art::Icon;

    namespace {
        // The same scattered numbers every frame, 0 to 1
        float scatter(int i, float step) { return std::fmod((i + 1) * step, 1.f); }
        float smooth(float from, float to, float value) {
            const float k = std::clamp((value - from) / (to - from), 0.f, 1.f);
            return k * k * (3.f - 2.f * k);
        }
        sf::FloatRect seen(const sf::RenderTarget& target) {
            const sf::View& view = target.getView();
            return {view.getCenter() - view.getSize() / 2.f, view.getSize()};
        }

        // ---- On the road ----

        void pothole(Painter& paint, const CampusHazard& hole) {
            const Point r(hole.size.x * 0.62f, hole.size.y * 0.66f);
            paint.ellipse(hole.at, r + Point(4.f, 3.f), sf::Color(98, 96, 92), sf::Color(98, 96, 92));
            paint.ellipse(hole.at + Point(-r.x * 0.35f, 1.f), {r.x * 0.75f, r.y}, sf::Color(20, 18, 18), sf::Color(38, 34, 32));
            paint.ellipse(hole.at + Point(r.x * 0.3f, -1.f), {r.x * 0.72f, r.y * 0.85f}, sf::Color(14, 13, 14), sf::Color(38, 34, 32));
            for (int i = 0; i < 4; ++i) {       // cracks in the tar around it
                const float a = 0.6f + i * 1.7f;
                const Point way(std::cos(a), std::sin(a));
                paint.line(hole.at + way.componentWiseMul(r), hole.at + way.componentWiseMul(r + Point(9.f, 7.f)), 1.4f, sf::Color(40, 38, 38));
            }
        }

        void breaker(Painter& paint, const CampusHazard& bump) {
            const Point size = bump.size.x < 40.f && bump.size.y < 40.f ? Point(42.f, 15.f) : bump.size, pos = bump.at - size / 2.f;
            const bool across = size.y > size.x;            // lies across a horizontal road
            const float length = std::max(size.x, size.y), width = std::min(size.x, size.y), stripe = length / 9.f;
            paint.rect(pos + Point(2.f, 3.f), size, faded(Night, 0.45f));
            paint.rect(pos, size, sf::Color(255, 206, 24));
            for (int i = 0; i < 9; i += 2) {
                const float from = i * stripe;
                if (across) paint.rect(pos + Point(0.f, from), {width, stripe}, sf::Color(24, 24, 28));
                else paint.rect(pos + Point(from, 0.f), {stripe, width}, sf::Color(24, 24, 28));
            }
            if (across) paint.rect(pos + Point(width * 0.3f, 0.f), {width * 0.2f, length}, faded(Cream, 0.35f));
            else paint.rect(pos + Point(0.f, width * 0.25f), {length, width * 0.2f}, faded(Cream, 0.35f));
        }

        // Water on the road. Only over a pothole do bubbles come up.
        void puddle(Painter& paint, Point at, int i, bool deep, float time) {
            const Point r(27.f + 5.f * scatter(i, 0.618f), 13.f + 3.f * scatter(i, 0.755f));
            const sf::Color edge(74, 98, 116), water(112, 146, 168);
            paint.ellipse(at, r + Point(3.f, 2.f), sf::Color(48, 56, 64), sf::Color(56, 62, 68));
            paint.ellipse(at + Point(r.x * 0.45f, -3.f), {r.x * 0.7f, r.y * 0.8f}, water, edge);
            paint.ellipse(at, r, water, edge);
            paint.ellipse(at - Point(r.x * 0.3f, r.y * 0.35f), {r.x * 0.4f, r.y * 0.2f}, faded(sf::Color::White, 0.55f), faded(sf::Color::White, 0.f));
            for (int k = 0; k < 2; ++k) {       // rings where drops fall
                const float t = std::fmod(time * 1.3f + i * 0.37f + k * 0.5f, 1.f);
                const Point c = at + Point((scatter(i + k * 7, 0.331f) - 0.5f) * r.x, (scatter(i + k * 5, 0.573f) - 0.5f) * r.y * 0.8f);
                paint.ring(c, 8.f * t, 8.f * t + 1.2f, faded(sf::Color::White, 0.7f * (1.f - t)));
            }
            if (!deep) return;
            for (int k = 0; k < 6; ++k) {
                const float t = std::fmod(time * 0.9f + k * 0.171f + i * 0.21f, 1.f), size = 2.f + 3.2f * std::sin(t * 3.14159f);
                const Point c = at + Point((scatter(k + i, 0.618f) - 0.5f) * r.x * 1.1f, (scatter(k * 3 + i, 0.755f) - 0.5f) * r.y - 9.f * t);
                paint.disc(c, size, faded(sf::Color(226, 244, 255), 0.95f * (1.f - t * t)));
                paint.disc(c, size * 0.6f, faded(sf::Color(120, 160, 184), 0.9f * (1.f - t * t)));
            }
        }

        // ---- Places ----

        void examGate(sf::RenderTarget& target, const ExamRide& exam) {
            const Point c = exam.gate();
            constexpr float half = 46.f, height = 58.f;
            Painter paint;
            paint.rect(c + Point(-half, -height), {2.f * half, height}, sf::Color(30, 24, 34), sf::Color(70, 58, 60));
            paint.rect(c + Point(-half, 0.f), {2.f * half, 8.f}, sf::Color(150, 140, 124));
            // Two iron leaves slide together
            const float shut = half * (1.f - exam.gateOpen());
            for (float side : {-1.f, 1.f}) {
                const float from = side < 0.f ? c.x - half : c.x + half - shut;
                if (shut > 1.f) paint.rect({from, c.y - height + 8.f}, {shut, height - 8.f}, faded(sf::Color(44, 96, 112), 0.55f));
                for (float x = 3.f; x < shut; x += 8.f)
                    paint.rect({side < 0.f ? from + x : from + shut - x - 3.f, c.y - height + 4.f}, {3.f, height - 4.f}, sf::Color(20, 60, 74));
                if (shut > 1.f)
                    for (float y : {-height + 12.f, -height * 0.45f, -8.f}) paint.rect({from, c.y + y}, {shut, 3.f}, sf::Color(20, 60, 74));
                paint.rect(c + Point(side < 0.f ? -half - 14.f : half, -height - 8.f), {14.f, height + 14.f}, Cream, sf::Color(206, 180, 140));
                paint.rect(c + Point(side < 0.f ? -half - 14.f : half, -height * 0.5f), {14.f, 5.f}, Red);
                paint.disc(c + Point(side * (half + 7.f), -height - 12.f), 6.f, Yellow, Gold);
            }
            paint.rect(c + Point(-half - 18.f, -height - 28.f), {2.f * half + 36.f, 22.f}, Red, RedDeep);
            paint.rect(c + Point(-half - 18.f, -height - 8.f), {2.f * half + 36.f, 3.f}, Yellow);
            paint.draw(target);
            Ui::text(target, Ui::Face::Bold, "EXAM HALL", 15.f, Cream, c + Point(0.f, -height - 17.f), Ui::Align::Centre);
        }

        void teaStall(sf::RenderTarget& target, Point c, float time) {
            Painter paint;
            paint.rect(c + Point(-46.f, -30.f), {5.f, 48.f}, sf::Color(104, 66, 32));
            paint.rect(c + Point(41.f, -30.f), {5.f, 48.f}, sf::Color(104, 66, 32));
            paint.rect(c + Point(-42.f, -26.f), {84.f, 30.f}, sf::Color(66, 40, 28), sf::Color(96, 60, 36));
            for (int i = 0; i < 6; ++i) {       // jars of biscuits
                paint.roundRect(c + Point(-37.f + i * 13.f, -13.f), {10.f, 14.f}, 3.f, i % 2 ? sf::Color(238, 190, 96) : sf::Color(196, 226, 226));
                paint.rect(c + Point(-37.f + i * 13.f, -15.f), {10.f, 3.f}, Red);
            }
            paint.rect(c + Point(-48.f, 0.f), {96.f, 7.f}, sf::Color(170, 116, 62));
            paint.rect(c + Point(-46.f, 7.f), {92.f, 13.f}, Plate, PlateDeep);
            for (int i = 0; i < 5; ++i) paint.flower(c + Point(-36.f + i * 18.f, 13.f), 5.f, 6, Yellow, Pink, Cream);
            // The kettle never stops
            const Point kettle = c + Point(26.f, -8.f);
            paint.ellipse(kettle, {11.f, 9.f}, sf::Color(214, 220, 224), sf::Color(120, 128, 136));
            paint.stroke({kettle + Point(-8.f, 0.f), kettle + Point(-17.f, -8.f)}, 5.f, 3.f, sf::Color(150, 158, 166));
            for (int i = 0; i < 3; ++i) {
                const float t = std::fmod(time * 0.5f + i / 3.f, 1.f);
                paint.disc(kettle + Point(-18.f + 6.f * std::sin(time + i * 2.f) * t, -12.f - 34.f * t), 4.f + 8.f * t, faded(sf::Color::White, 0.42f * (1.f - t)), faded(sf::Color::White, 0.f));
            }
            for (int i = 0; i < 8; ++i) {       // striped awning with a scalloped edge
                const sf::Color cloth = i % 2 ? Cream : Red;
                const float x = -56.f + i * 14.f;
                paint.convex({c + Point(x * 0.86f, -46.f), c + Point((x + 14.f) * 0.86f, -46.f), c + Point(x + 14.f, -28.f), c + Point(x, -28.f)}, cloth, mixed(cloth, Night, 0.18f));
                paint.disc(c + Point(x + 7.f, -28.f), 7.f, mixed(cloth, Night, 0.18f));
            }
            paint.draw(target);
            Ui::text(target, Ui::Face::Bold, "CHA  5 TK", 12.f, Yellow, c + Point(0.f, -56.f), Ui::Align::Centre);
        }

        void startLine(Painter& paint) {
            for (int i = 0; i < 24; ++i)
                paint.rect({966.f + (i % 3) * 7.f, 1412.f + (i / 3) * 7.5f}, {7.f, 7.5f}, (i / 3 + i % 3) % 2 ? sf::Color::White : sf::Color(20, 20, 24));
        }

        // Carpet, flowers and a photographer at a sight that still needs its picture
        void photoStop(Painter& paint, const RideStop& stop, bool next, float posing, float time) {
            const Point c = stop.at;
            const float k = stop.done ? 0.35f : 1.f;
            paint.roundRect(c - Point(50.f, 25.f), {100.f, 50.f}, 6.f, faded(Gold, k));
            paint.roundRect(c - Point(47.f, 22.f), {94.f, 44.f}, 5.f, faded(Red, k), faded(RedDeep, k));
            paint.roundFrame(c - Point(41.f, 16.f), {82.f, 32.f}, 4.f, 2.f, faded(Yellow, 0.7f * k));
            for (Point corner : {Point(-54.f, -28.f), Point(54.f, -28.f), Point(-54.f, 28.f), Point(54.f, 28.f)}) {
                paint.disc(c + corner, 9.f, sf::Color(40, 120, 60), sf::Color(24, 82, 44));
                paint.flower(c + corner, 8.f, 7, Yellow, sf::Color(255, 140, 30), Red, time * 0.2f);
            }
            if (stop.done) return;
            // The photographer stands behind a tripod
            const Point cam = c + Point(88.f, -14.f);
            paint.disc(cam + Point(10.f, -16.f), 7.f, sf::Color(214, 160, 116));
            paint.roundRect(cam + Point(3.f, -10.f), {15.f, 20.f}, 4.f, sf::Color(40, 70, 130));
            paint.rect(cam + Point(5.f, 9.f), {4.f, 12.f}, sf::Color(36, 32, 40));
            paint.rect(cam + Point(12.f, 9.f), {4.f, 12.f}, sf::Color(36, 32, 40));
            for (float x : {-9.f, 0.f, 9.f}) paint.line(cam + Point(-8.f, -4.f), cam + Point(-8.f + x, 20.f), 2.f, Night);
            Art::icon(paint, Icon::Camera, cam + Point(-8.f, -8.f), 20.f, Night);
            if (!next) return;
            const float beat = 0.5f + 0.5f * std::sin(time * 3.f);
            paint.ring(c, 58.f + 4.f * beat, 61.f + 4.f * beat, faded(Yellow, 0.7f));
            if (posing > 0.f) paint.ring(c, 58.f, 67.f, Yellow, -1.5708f, -1.5708f + 6.2832f * posing);
        }

        // Strings of little flags over the road
        void bunting(Painter& paint, Point from, Point to, float time) {
            const auto rope = curve(from, (from + to) / 2.f + Point(0.f, 34.f), to, 14);
            paint.stroke(rope, 1.6f, 1.6f, Cream);
            const sf::Color cloth[] = {Red, Yellow, Green, Pink, Sky};
            for (std::size_t i = 0; i + 1 < rope.size(); ++i) {
                const Point at = (rope[i] + rope[i + 1]) / 2.f;
                const sf::Color colour = cloth[i % 5];
                paint.triangle(at - Point(5.f, 0.f), at + Point(5.f, 0.f), at + Point(2.f * std::sin(time * 3.f + i), 12.f), colour, colour, mixed(colour, Night, 0.25f));
            }
        }

        void tag(sf::RenderTarget& target, const std::string& words, Point at, sf::Color colour) {
            const float width = Ui::textWidth(target, Ui::Face::Bold, words, 13.f) + 16.f;
            Painter plate;
            plate.roundRect(at - Point(width / 2.f, 10.f), {width, 20.f}, 7.f, faded(Night, 0.88f));
            plate.roundFrame(at - Point(width / 2.f, 10.f), {width, 20.f}, 7.f, 1.4f, colour);
            plate.draw(target);
            Ui::text(target, Ui::Face::Bold, words, 13.f, Cream, at, Ui::Align::Centre);
        }

        // ---- Light ----

        constexpr float LampReach = 165.f, BeamReach = 320.f;

        void night(sf::RenderTarget& target, const NightRide& ride, const Rickshaw& player, const std::vector<Point>& lamps) {
            const sf::FloatRect view = seen(target);
            const float lit = ride.lamps();
            std::vector<Point> near;
            for (Point lamp : lamps)
                if (sf::FloatRect(view.position - Point(200.f, 200.f), view.size + Point(400.f, 400.f)).contains(lamp)) near.push_back(lamp);

            // One dark sheet, thinner where there is light
            const float cell = std::max(14.f, view.size.x / 110.f);
            const Point first(std::floor(view.position.x / cell) * cell, std::floor(view.position.y / cell) * cell);
            const int across = (int)(view.size.x / cell) + 3, down = (int)(view.size.y / cell) + 3;
            std::vector<sf::Color> shade(across * down);
            for (int y = 0; y < down; ++y)
                for (int x = 0; x < across; ++x) {
                    const float dark = darknessAt(first + Point(x * cell, y * cell), player, near, lit);
                    // Lit ground is a little warm, like a tungsten bulb
                    sf::Color colour = mixed(sf::Color(255, 186, 84), sf::Color(5, 8, 26), std::min(1.f, dark * 1.6f));
                    colour.a = (std::uint8_t)(255.f * (0.10f + 0.83f * dark));
                    shade[y * across + x] = colour;
                }
            sf::VertexArray sheet(sf::PrimitiveType::Triangles, 6 * (across - 1) * (down - 1));
            std::size_t corner = 0;
            for (int y = 0; y + 1 < down; ++y)
                for (int x = 0; x + 1 < across; ++x)
                    for (const auto& [dx, dy] : {std::pair(0, 0), {1, 0}, {0, 1}, {1, 0}, {1, 1}, {0, 1}})
                        sheet[corner++] = {first + Point((x + dx) * cell, (y + dy) * cell), shade[(y + dy) * across + x + dx]};
            target.draw(sheet);

            // Windows glow; candles when the electricity is gone
            Painter glow;
            int n = 0;
            for (const auto& b : buildCampusBuildings()) {
                const int columns = std::max(1, (int)(b.width / 30.f)), rows = std::max(1, (int)(b.height / 35.f));
                for (int r = 0; r < rows; ++r)
                    for (int c = 0; c < columns; ++c, ++n) {
                        const float luck = scatter(n, 0.618f);
                        const float strength = luck < 0.45f ? 0.85f * lit : 0.f, candle = luck > 0.86f ? 0.5f * (1.f - lit) : 0.f;
                        if (strength + candle <= 0.02f) continue;
                        const Point at(b.x + 13.5f + c * 28.f, b.y + 21.f + r * 33.f);
                        if (!view.contains(at)) continue;
                        const sf::Color warm = strength > candle ? sf::Color(255, 226, 130) : sf::Color(255, 150, 50);
                        glow.disc(at, 20.f, faded(warm, 0.35f * (strength + candle)), faded(warm, 0.f));
                        glow.rect(at - Point(5.5f, 7.f), {11.f, 14.f}, faded(warm, strength + candle));
                    }
            }
            if (lit > 0.05f)
                for (Point lamp : near) {
                    glow.disc(lamp + Point(11.f, -10.f), 26.f, faded(sf::Color(255, 224, 140), 0.6f * lit), faded(sf::Color(255, 224, 140), 0.f));
                    glow.disc(lamp + Point(11.f, -10.f), 5.f, faded(sf::Color(255, 246, 214), lit));
                }
            // A lantern marks every hall that is still open
            for (const auto& hall : ride.halls())
                if (!hall.done) glow.disc(hall.at, 62.f, faded(Yellow, 0.36f), faded(Yellow, 0.f));
            glow.draw(target);
        }

        void teaGlass(Painter& paint, Point c, const TeaRide& ride, float time) {
            const float lean = std::clamp(ride.swing().x, -1.3f, 1.3f) * 3.f;
            paint.convex({c + Point(-6.f, -9.f), c + Point(6.f, -9.f), c + Point(4.5f, 7.f), c + Point(-4.5f, 7.f)}, faded(sf::Color::White, 0.55f));
            const float top = 5.5f - 12.f * ride.tea();
            paint.convex({c + Point(-5.f, top + lean), c + Point(5.f, top - lean), c + Point(3.8f, 6.f), c + Point(-3.8f, 6.f)}, sf::Color(178, 92, 34));
            for (int i = 0; i < 3; ++i) {
                const float t = std::fmod(time * 0.8f + i / 3.f, 1.f);
                paint.disc(c + Point(3.f * std::sin(time * 3.f + i * 2.f), -12.f - 16.f * t), 2.f + 3.f * t, faded(sf::Color::White, 0.5f * (1.f - t)), faded(sf::Color::White, 0.f));
            }
        }

        void fallingRain(sf::RenderTarget& target, float time) {
            const sf::FloatRect view = seen(target);
            const Point corner = view.position, size = view.size + Point(120.f, 120.f), fall(-190.f, 980.f);
            auto wrap = [](float v, float length) { return v - std::floor(v / length) * length; };
            Painter paint;
            const int drops = (int)std::min(420.f, size.x * size.y / 4600.f);
            for (int i = 0; i < drops; ++i) {
                const float near = 0.55f + 0.45f * scatter(i, 0.414f);
                const Point move = fall * (near * time);
                const Point at(corner.x - 60.f + wrap(scatter(i, 0.618034f) * size.x + move.x - corner.x, size.x),
                               corner.y - 60.f + wrap(scatter(i, 0.754878f) * size.y + move.y - corner.y, size.y));
                paint.line(at, at + fall * (0.030f * near), 1.1f + 0.7f * near, faded(sf::Color(206, 226, 240), 0.34f * near));
            }
            for (int i = 0; i < drops / 3; ++i) {      // splashes on the ground
                const float t = std::fmod(time * 2.4f + scatter(i, 0.37f), 1.f);
                const float turn = std::floor(time * 2.4f + scatter(i, 0.37f));
                const Point at = corner + Point(scatter((int)(i * 13 + turn * 7), 0.618034f) * view.size.x, scatter((int)(i * 17 + turn * 5), 0.754878f) * view.size.y);
                paint.ellipse(at, {1.f + 5.f * t, 0.6f + 2.4f * t}, faded(sf::Color::White, 0.f), faded(sf::Color::White, 0.4f * (1.f - t)));
            }
            paint.draw(target);
        }

        void sheet(sf::RenderTarget& target, sf::Color colour) {
            const sf::FloatRect view = seen(target);
            sf::RectangleShape all(view.size);
            all.setPosition(view.position);
            all.setFillColor(colour);
            target.draw(all);
        }
    }

    void ground(sf::RenderTarget& target, const SpecialMission& ride, const Rickshaw& player, float time) {
        static const std::vector<CampusHazard> always = buildCampusHazards();
        const bool wet = ride.rain() > 0.f;
        Painter road;
        int i = 0;
        for (const auto* list : {&always, &ride.hazards()})
            for (const auto& hazard : *list) {
                ++i;
                if (hazard.kind == Kind::Breaker) breaker(road, hazard);
                else if (wet) puddle(road, hazard.at, i, hazard.kind == Kind::Pothole, time);
                else if (hazard.kind == Kind::Pothole) pothole(road, hazard);
            }
        if (wet && player.getSpeed() > 60.f) {      // spray from the wheels
            const auto wheels = player.getWheels();
            for (int w = 0; w < 3; ++w)
                for (int k = 0; k < 5; ++k) {
                    const float t = std::fmod(time * 3.f + k * 0.2f + w * 0.07f, 1.f);
                    const Point side = player.getVelocity().normalized().perpendicular() * ((k % 2 ? 1.f : -1.f) * 13.f * t);
                    road.disc(wheels[w] - player.getVelocity() * (0.10f * t) + side - Point(0.f, 10.f * t * (1.f - t) * 4.f), 1.4f + 2.f * t, faded(sf::Color(214, 232, 244), 0.65f * (1.f - t)));
                }
        }
        if (ride.ride == SpecialRide::Race) startLine(road);
        if (ride.ride == SpecialRide::Vip) {
            const auto& vip = static_cast<const VipRide&>(ride);
            bool next = true;
            for (const auto& stop : vip.sights()) {
                photoStop(road, stop, next && !stop.done, vip.posing(), time);
                if (!stop.done) next = false;
            }
            bunting(road, {1120.f, 268.f}, {1275.f, 268.f}, time);
            bunting(road, {1375.f, 1120.f}, {1445.f, 1120.f}, time);
            bunting(road, {1052.f, 868.f}, {1128.f, 868.f}, time);
            bunting(road, {1795.f, 340.f}, {1875.f, 340.f}, time);
        }
        road.draw(target);
        if (ride.ride == SpecialRide::Exam) examGate(target, static_cast<const ExamRide&>(ride));
        if (ride.ride == SpecialRide::Tea) teaStall(target, static_cast<const TeaRide&>(ride).stall(), time);
    }

    float darknessAt(Point point, const Rickshaw& player, const std::vector<Point>& lamps, float lampLight) {
        float light = 0.f;
        // The headlight, and a little around the rickshaw itself
        const Point away = point - Point(player.getX(), player.getY());
        const float distance = away.length();
        light = 0.75f * (1.f - smooth(20.f, 85.f, distance));
        if (distance > 1.f && distance < BeamReach) {
            const Point ahead(std::cos(player.getHeading()), std::sin(player.getHeading()));
            const float straight = away.dot(ahead) / distance;
            light = std::max(light, smooth(0.83f, 0.975f, straight) * (1.f - smooth(BeamReach * 0.45f, BeamReach, distance)));
        }
        for (Point lamp : lamps) {
            const float reach = (point - lamp - Point(4.f, 40.f)).length();
            if (reach < LampReach) light = std::max(light, 0.75f * lampLight * (1.f - smooth(LampReach * 0.25f, LampReach, reach)));
        }
        return 1.f - std::clamp(light, 0.f, 1.f);
    }

    void light(sf::RenderTarget& target, const SpecialMission& ride, const Rickshaw& player, const std::vector<Point>& lamps) {
        if (ride.rain() > 0.f) sheet(target, sf::Color(22, 38, 62, (std::uint8_t)(112.f * ride.rain())));
        if (ride.darkness() > 0.f) night(target, static_cast<const NightRide&>(ride), player, lamps);
    }

    void air(sf::RenderTarget& target, const SpecialMission& ride, const Rickshaw& player, float time) {
        if (ride.ride == SpecialRide::Tea && ride.isPassengerPicked()) {
            const Point back(-std::cos(player.getHeading()) * 9.f, -std::sin(player.getHeading()) * 9.f - 27.f);
            Painter glass;
            teaGlass(glass, Point(player.getX(), player.getY()) + back, static_cast<const TeaRide&>(ride), time);
            glass.draw(target);
        }
        if (ride.ride == SpecialRide::Race) {
            const Rickshaw& rival = static_cast<const RaceRide&>(ride).rival();
            tag(target, RaceRide::rivalName(), {rival.getX(), rival.getY() - 62.f}, Red);
        }
        if (ride.ride == SpecialRide::Exam && static_cast<const ExamRide&>(ride).friendIsWaiting())
            tag(target, "He has the admit card", static_cast<const ExamRide&>(ride).friendAt() + Point(43.f, -76.f), Yellow);
        if (ride.ride == SpecialRide::Night && ride.isPassengerPicked())
            for (const auto& hall : static_cast<const NightRide&>(ride).halls())
                if (!hall.done && hall.at != Point(ride.getTargetX(), ride.getTargetY())) tag(target, hall.name, hall.at - Point(0.f, 40.f), Yellow);
        if (ride.rain() > 0.f) {
            fallingRain(target, time);
            const float flash = static_cast<const RainRide&>(ride).lightning();
            if (flash > 0.f) sheet(target, sf::Color(226, 236, 255, (std::uint8_t)(120.f * flash * flash)));
        }
        if (ride.ride == SpecialRide::Vip) {
            const float flash = static_cast<const VipRide&>(ride).flash();
            if (flash > 0.f) sheet(target, sf::Color(255, 255, 255, (std::uint8_t)(215.f * flash * flash)));
        }
    }
}
}
