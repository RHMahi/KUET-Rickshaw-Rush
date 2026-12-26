#include "../include/RickshawArt.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace KUET {
namespace Art {

    namespace {
        using Point = sf::Vector2f;
        using namespace Enamel;
        constexpr float Pi = 3.14159265f;

        Point onCircle(float angle) { return {std::cos(angle), std::sin(angle)}; }

        // ---- The parts of the backdrop ----

        void palm(Painter& paint, Point foot, float size, float lean, sf::Color colour) {
            const Point top = foot + Point(lean * size, -size);
            paint.stroke(curve(foot, foot + Point(lean * size * 0.1f, -size * 0.6f), top), size * 0.055f, size * 0.03f, colour);
            for (int i = 0; i < 9; ++i) {
                const float side = (i - 4) / 4.f;       // -1 left to 1 right
                const Point tip = top + Point(side * size * 0.42f, (std::abs(side) * 0.42f - 0.2f) * size);
                const Point bend = top + Point(side * size * 0.26f, -size * (0.28f - 0.08f * std::abs(side)));
                paint.stroke(curve(top, bend, tip, 8), size * 0.05f, size * 0.004f, colour);
            }
        }

        // The Shaheed Minar: a mother and her sons, the middle one bowing
        void minar(Painter& paint, Point foot, float size, sf::Color colour) {
            auto frame = [&](float x, float width, float height, float bow) {
                const float bar = size * 0.022f;
                for (int i = 0; i < 3; ++i) {
                    const float left = foot.x + x - width / 2.f + i * (width - bar) / 2.f;
                    paint.rect({left, foot.y - height}, {bar, height}, colour);
                    if (bow > 0.f)
                        paint.quad({left, foot.y - height}, {left + bar, foot.y - height},
                                   {left + bar + bow, foot.y - height - bow}, {left + bow, foot.y - height - bow}, colour, colour);
                }
                paint.rect({foot.x + x - width / 2.f, foot.y - height}, {width, bar}, colour);
                if (bow > 0.f)
                    paint.rect({foot.x + x - width / 2.f + bow, foot.y - height - bow}, {width, bar * 1.2f}, colour);
            };
            frame(0.f, size * 0.30f, size * 0.62f, size * 0.12f);
            for (float side : {-1.f, 1.f}) {
                frame(side * size * 0.31f, size * 0.20f, size * 0.52f, 0.f);
                frame(side * size * 0.54f, size * 0.17f, size * 0.38f, 0.f);
            }
            for (int i = 0; i < 3; ++i)
                paint.rect({foot.x - size * (0.72f + i * 0.06f), foot.y - size * 0.03f * (2 - i)},
                           {size * (1.44f + i * 0.12f), size * 0.032f}, colour);
        }

        void boat(Painter& paint, Point at, float size) {
            paint.convex({at + Point(-size, -size * 0.24f), at + Point(-size * 0.6f, 0.f), at + Point(size * 0.6f, 0.f),
                          at + Point(size, -size * 0.3f), at + Point(size * 0.4f, -size * 0.1f), at + Point(-size * 0.5f, -size * 0.1f)},
                         Night);
            paint.line(at + Point(0.f, -size * 0.1f), at + Point(0.f, -size * 1.35f), size * 0.05f, Night);
            paint.convex({at + Point(size * 0.06f, -size * 1.3f), at + Point(size * 0.72f, -size * 0.85f),
                          at + Point(size * 0.62f, -size * 0.35f), at + Point(size * 0.06f, -size * 0.22f)}, Red, Pink);
        }

        Painter paintScene(Point size, float contentWidth) {
            Painter paint;
            const float w = size.x, h = size.y, horizon = h * 0.68f;
            const float unit = std::min(h, w * 0.75f);
            const Point sun(w / 2.f, horizon);

            // Sky, and the rays that every rickshaw painter puts behind the sun
            const sf::Color dusk(16, 32, 84), plum(116, 28, 98), ember(238, 104, 44);
            paint.rect({0.f, 0.f}, {w, horizon * 0.55f}, dusk, plum);
            paint.rect({0.f, horizon * 0.55f}, {w, horizon * 0.45f}, plum, ember);
            constexpr int Rays = 27;     // odd, so the picture is the same on both sides
            const float reach = std::hypot(w, h);
            for (int i = 0; i < Rays; i += 2) {
                const float a = Pi + Pi * i / Rays, b = Pi + Pi * (i + 1) / Rays;
                paint.triangle(sun, sun + reach * onCircle(a), sun + reach * onCircle(b),
                               faded(Yellow, 0.42f), faded(Yellow, 0.05f), faded(Yellow, 0.05f));
            }
            paint.disc(sun, unit * 0.40f, faded(Yellow, 0.55f), faded(Yellow, 0.f));
            paint.disc(sun, unit * 0.25f, Yellow, sf::Color(255, 150, 40));

            for (int i = 0; i < 7; ++i) {       // birds going home
                const Point at(w * (0.16f + 0.035f * i), h * (0.27f - 0.022f * (i % 4)));
                const float wing = unit * 0.014f;
                for (float side : {-1.f, 1.f})
                    paint.stroke(curve(at, at + Point(side * wing * 0.5f, -wing * 0.9f), at + Point(side * wing * 1.4f, -wing * 0.2f), 5),
                                 wing * 0.28f, wing * 0.06f, faded(Night, 0.8f));
            }

            // The far bank
            const sf::Color bank(44, 18, 62);
            for (int i = 0; i * unit * 0.055f < w + unit * 0.1f; ++i)
                paint.disc({i * unit * 0.055f, horizon}, unit * (0.028f + 0.018f * ((i * 7) % 5) / 4.f), bank);
            minar(paint, {w * 0.86f, horizon}, unit * 0.30f, bank);
            palm(paint, {w * 0.10f, horizon}, unit * 0.40f, 0.10f, bank);
            palm(paint, {w * 0.15f, horizon}, unit * 0.29f, -0.14f, bank);
            palm(paint, {w * 0.70f, horizon}, unit * 0.24f, -0.08f, bank);

            // Pond with the sun on it
            paint.rect({0.f, horizon}, {w, h - horizon}, sf::Color(206, 84, 66), sf::Color(9, 58, 84));
            for (int i = 0; i < 12; ++i) {
                const float y = horizon + (h - horizon) * (0.05f + 0.075f * i);
                const float half = unit * (0.24f - 0.012f * i) * (0.65f + 0.35f * ((i * 5) % 4) / 3.f);
                paint.ellipse({sun.x + unit * 0.03f * ((i * 3) % 5 - 2), y}, {half, unit * 0.005f}, faded(Yellow, 0.85f), faded(Yellow, 0.1f));
            }
            boat(paint, {w * 0.29f, horizon + (h - horizon) * 0.16f}, unit * 0.055f);

            // Lotus in front
            const float spread = unit * 0.15f;
            for (int i = 0; i * spread < w + spread; ++i) {
                const Point at(i * spread * 1.04f, h - unit * (0.02f + 0.03f * ((i * 3) % 4) / 3.f));
                paint.ellipse(at, {spread * 0.62f, spread * 0.17f}, Green, sf::Color(10, 92, 74));
                if (i % 2 == 0) lotus(paint, at + Point(spread * 0.1f, 0.f), spread * (0.62f + 0.12f * (i % 3)), i % 4 ? Cream : Pink);
            }

            const float room = (w - contentWidth) / 2.f;
            if (room > 250.f) {
                const float bird = std::min(room * 0.92f, h * 0.56f);
                for (float side : {-1.f, 1.f}) {
                    paint.at = sf::Transform();
                    paint.at.translate({side < 0.f ? room * 0.5f : w - room * 0.5f, h - unit * 0.045f});
                    paint.at.scale({-side, 1.f});
                    peacock(paint, bird);
                }
                paint.at = sf::Transform();
            }
            return paint;
        }

        Painter paintPlate(Point pos, Point size) {
            Painter paint;
            for (int i = 6; i > 0; --i)     // soft shadow
                paint.roundRect(pos + Point(-i * 3.f, 6.f - i * 2.f), size + Point(i * 6.f, i * 5.f), 14.f + i * 3.f, faded(Night, 0.10f));

            const float band = PlateBorder;
            paint.roundRect(pos, size, 14.f, sf::Color(232, 44, 52), sf::Color(168, 16, 38));
            paint.roundFrame(pos, size, 14.f, 2.f, Yellow);

            // Lotus buds and dots around the band
            auto edge = [&](Point from, Point to, float inward) {
                const Point way = to - from;
                const float length = way.length();
                const int count = std::max(1, (int)std::lround(length / 26.f));
                const Point step = way / (float)count;
                for (int i = 0; i < count; ++i) {
                    const Point bud = from + step * (i + 0.5f) - onCircle(inward) * 4.6f;
                    for (float turn : {-0.95f, 0.95f, 0.f})
                        paint.petal(bud, inward + turn, turn == 0.f ? 9.5f : 8.f, 5.f, Yellow, turn == 0.f ? Cream : Yellow);
                    if (i) paint.disc(from + step * (float)i, 1.8f, sf::Color(255, 140, 170));
                }
            };
            const float mid = band / 2.f + 0.5f, in = band + 8.f;
            edge(pos + Point(in, mid), pos + Point(size.x - in, mid), Pi / 2.f);
            edge(pos + Point(size.x - mid, in), pos + Point(size.x - mid, size.y - in), Pi);
            edge(pos + Point(size.x - in, size.y - mid), pos + Point(in, size.y - mid), -Pi / 2.f);
            edge(pos + Point(mid, size.y - in), pos + Point(mid, in), 0.f);

            const Point inner(band, band);
            paint.roundRect(pos + inner, size - 2.f * inner, 6.f, Plate, PlateDeep);
            paint.roundFrame(pos + inner, size - 2.f * inner, 6.f, 2.f, Yellow);
            for (float x : {0.f, 1.f})
                for (float y : {0.f, 1.f}) {
                    const Point at = pos + Point(band * 0.75f + x * (size.x - band * 1.5f), band * 0.75f + y * (size.y - band * 1.5f));
                    paint.disc(at, 13.f, Yellow, Gold);
                    paint.flower(at, 12.f, 8, Cream, Pink, Yellow);
                }
            return paint;
        }
    }

    void backdrop(sf::RenderTarget& target, float time, float contentWidth) {
        static Painter scene;
        static Point painted;
        static float paintedWidth = -1.f;
        const Point size = target.getView().getSize();
        if (size != painted || contentWidth != paintedWidth) {
            scene = paintScene(size, contentWidth);
            painted = size;
            paintedWidth = contentWidth;
        }
        scene.draw(target);

        // Light plays on the water
        Painter glints;
        const float horizon = size.y * 0.68f;
        for (int i = 0; i < 16; ++i) {
            const float glow = std::sin(time * (0.7f + 0.05f * i) + i * 1.9f);
            if (glow <= 0.f) continue;
            const Point at(size.x * std::fmod(0.13f + i * 0.381f, 1.f), horizon + (size.y - horizon) * (0.1f + 0.7f * std::fmod(i * 0.27f, 1.f)));
            glints.ellipse(at, {10.f + 16.f * glow, 1.6f}, faded(Cream, 0.55f * glow), faded(Cream, 0.f));
        }
        glints.draw(target);
    }

    void neonRickshaw(sf::RenderTarget& target, float time, const sf::FloatRect& plate) {
        static sf::Texture photo;
        static const bool loaded = photo.loadFromFile("assets/images/neon-rickshaw.jpg");
        if (!loaded) return backdrop(target, time, plate.size.x + 80.f);
        photo.setSmooth(true);

        const Point size = target.getView().getSize(), picture(photo.getSize());
        const float scale = std::max(size.x / picture.x, size.y / picture.y);
        const Point shown = picture * scale;
        const float blank = 0.437f * shown.y;     // the middle of the part without detail
        sf::Sprite sprite(photo);
        sprite.setScale({scale, scale});
        sprite.setPosition({(size.x - shown.x) / 2.f, std::clamp(plate.getCenter().y - blank, size.y - shown.y, 0.f)});
        target.draw(sprite);

        // Darker at the top and the bottom, where words stand on the picture
        Painter shade;
        shade.rect({0.f, 0.f}, {size.x, size.y / 2.f}, faded(Night, 0.45f), faded(Night, 0.08f));
        shade.rect({0.f, size.y / 2.f}, {size.x, size.y / 2.f}, faded(Night, 0.08f), faded(Night, 0.4f));
        shade.draw(target);
    }

    void valance(sf::RenderTarget& target, float time) {
        Painter paint;
        const float w = target.getView().getSize().x;
        const int count = std::max(4, (int)std::lround(w / 46.f));
        const float step = w / count;
        const sf::Color cloth[] = {Red, Green, Pink, sf::Color(20, 110, 170)};
        paint.rect({0.f, 10.f}, {w, 20.f}, faded(Night, 0.5f), faded(Night, 0.f));
        for (int i = 0; i <= count; ++i) {      // tassels hang behind the scallops
            const float swing = std::sin(time * 1.6f + i * 0.45f) * 2.6f;
            const Point top(i * step, 12.f), end(i * step + swing, 34.f);
            paint.line(top, end, 2.f, Gold);
            paint.disc(end, 3.6f, Yellow, Gold);
            for (float side : {-1.f, 0.f, 1.f}) paint.line(end, end + Point(side * 3.f + swing * 0.4f, 10.f), 2.f, i % 2 ? Pink : Yellow);
        }
        for (int i = 0; i < count; ++i) {
            const Point centre((i + 0.5f) * step, 10.f);
            paint.ellipse(centre, {step * 0.5f, 19.f}, Yellow, Yellow);
            paint.ellipse(centre, {step * 0.5f - 3.f, 16.f}, cloth[i % 4], mixed(cloth[i % 4], Night, 0.25f));
            paint.flower(centre + Point(0.f, 7.f), 6.f, 6, Cream, Yellow, cloth[(i + 1) % 4]);
        }
        paint.rect({0.f, 0.f}, {w, 10.f}, RedDeep, Red);
        paint.rect({0.f, 9.f}, {w, 2.5f}, Yellow);
        for (int i = 0; i * 14.f < w; ++i) paint.disc({7.f + i * 14.f, 4.6f}, 1.9f, Yellow);
        paint.draw(target);
    }

    void plate(sf::RenderTarget& target, Point pos, Point size) {
        // Painted once, then kept: a screen shows the same few plates in every frame
        struct Kept { Point pos, size; Painter paint; };
        static std::vector<Kept> plates;
        auto same = [&](const Kept& k) { return k.pos == pos && k.size == size; };
        auto found = std::find_if(plates.begin(), plates.end(), same);
        if (found == plates.end()) {
            if (plates.size() >= 12) plates.erase(plates.begin());
            plates.push_back({pos, size, paintPlate(pos, size)});
            found = plates.end() - 1;
        }
        found->paint.draw(target);
    }

    void lotus(Painter& paint, Point base, float size, sf::Color colour) {
        const sf::Color heart = mixed(colour, Pink, 0.55f);
        for (float turn : {-1.15f, 1.15f, -0.78f, 0.78f, -0.4f, 0.4f, 0.f}) {
            const float length = size * (0.72f + 0.28f * std::cos(turn));
            paint.petal(base, -Pi / 2.f + turn, length + size * 0.04f, size * 0.40f, mixed(heart, Night, 0.35f), mixed(colour, Night, 0.35f));
            paint.petal(base, -Pi / 2.f + turn, length, size * 0.35f, heart, colour);
        }
    }

    void peacock(Painter& paint, float size) {
        const Point rump(0.f, -size * 0.17f);
        const sf::Color stem(12, 92, 78), leaf(24, 138, 96), blue(18, 74, 170), deep(10, 34, 96);

        // The fan, from the longest feathers at the back to the shortest
        for (int row = 0; row < 5; ++row) {
            const float reach = size * (0.80f - 0.135f * row);
            const int count = 19 - 2 * row;
            const float eye = size * (0.062f - 0.005f * row);
            for (int i = 0; i < count; ++i) {
                const float angle = Pi * 0.955f + Pi * 1.09f * (i + (row % 2 ? 0.5f : 0.f)) / (count - (row % 2 ? 0 : 1));
                const Point way = onCircle(angle), at = rump + way * (reach - eye);
                if (angle > Pi * 2.06f) continue;
                paint.line(rump, at, size * 0.008f, stem);
                paint.petal(rump + way * (reach - eye * 3.4f), angle, eye * 4.4f, eye * 2.5f, stem, leaf);
                paint.disc(at, eye * 0.86f, Gold, Yellow);
                paint.disc(at - way * eye * 0.1f, eye * 0.62f, Sky, sf::Color(20, 150, 170));
                paint.disc(at - way * eye * 0.2f, eye * 0.38f, deep);
            }
        }

        // Legs, body, neck and head
        for (float x : {-0.035f, 0.035f}) {
            const Point foot(size * x, 0.f);
            paint.line({size * x, -size * 0.12f}, foot, size * 0.014f, Gold);
            paint.line(foot + Point(-size * 0.02f, 0.f), foot + Point(size * 0.045f, 0.f), size * 0.012f, Gold);
        }
        paint.ellipse({0.f, -size * 0.21f}, {size * 0.105f, size * 0.135f}, blue, deep);
        const Point head(size * 0.045f, -size * 0.515f);
        paint.stroke(curve({0.f, -size * 0.22f}, {-size * 0.075f, -size * 0.42f}, head), size * 0.155f, size * 0.062f, blue);
        paint.disc(head, size * 0.042f, sf::Color(34, 104, 206), blue);
        paint.triangle(head + Point(size * 0.030f, -size * 0.018f), head + Point(size * 0.098f, size * 0.010f),
                       head + Point(size * 0.030f, size * 0.020f), Yellow, Gold, Gold);
        paint.disc(head + Point(size * 0.012f, -size * 0.006f), size * 0.015f, Cream);
        paint.disc(head + Point(size * 0.015f, -size * 0.006f), size * 0.008f, Night);
        for (int i = 0; i < 5; ++i) {       // crest
            const Point tip = head + onCircle(-Pi / 2.f + (i - 2.4f) * 0.27f) * size * 0.108f;
            paint.line(head + Point(-size * 0.004f, -size * 0.03f), tip, size * 0.006f, Yellow);
            paint.disc(tip, size * 0.013f, Sky, blue);
        }
        for (int row = 0; row < 4; ++row)   // painted scales on the breast
            for (int i = 0; i < 4 - row % 2; ++i)
                paint.ring({size * (-0.052f + 0.035f * i + (row % 2 ? 0.0175f : 0.f)), -size * (0.285f - 0.043f * row)},
                           size * 0.012f, size * 0.017f, faded(Yellow, 0.85f), 0.f, Pi);
    }

    void icon(Painter& paint, Icon icon, Point c, float size, sf::Color colour) {
        const float s = size / 2.f;     // icons fill a square of this half width
        auto p = [&](float x, float y) { return c + Point(x * s, y * s); };
        const sf::Color shade = mixed(colour, Night, 0.55f);
        switch (icon) {
            case Icon::Coin:
                paint.disc(c, s, Yellow, Gold);
                paint.ring(c, s * 0.72f, s * 0.82f, sf::Color(150, 88, 10));
                paint.flower(c, s * 0.62f, 6, sf::Color(170, 100, 14), sf::Color(150, 88, 10), Yellow);
                break;
            case Icon::Cup:
                paint.ring(p(-0.52f, -0.4f), s * 0.24f, s * 0.38f, colour);
                paint.ring(p(0.52f, -0.4f), s * 0.24f, s * 0.38f, colour);
                paint.convex({p(-0.6f, -0.9f), p(0.6f, -0.9f), p(0.52f, -0.1f), p(0.2f, 0.32f), p(-0.2f, 0.32f), p(-0.52f, -0.1f)}, colour);
                paint.rect(p(-0.1f, 0.3f), {s * 0.2f, s * 0.4f}, colour);
                paint.roundRect(p(-0.5f, 0.66f), {s, s * 0.26f}, s * 0.08f, colour);
                break;
            case Icon::Lock:
                paint.ring(p(0.f, -0.2f), s * 0.36f, s * 0.56f, colour, Pi, 2.f * Pi);
                paint.rect(p(-0.56f, -0.22f), {s * 0.2f, s * 0.3f}, colour);
                paint.rect(p(0.36f, -0.22f), {s * 0.2f, s * 0.3f}, colour);
                paint.roundRect(p(-0.76f, -0.02f), {s * 1.52f, s * 0.98f}, s * 0.16f, colour);
                paint.disc(p(0.f, 0.38f), s * 0.16f, shade);
                paint.rect(p(-0.07f, 0.38f), {s * 0.14f, s * 0.32f}, shade);
                break;
            case Icon::Drop:
                paint.disc(p(0.f, 0.3f), s * 0.62f, colour);
                paint.triangle(p(-0.58f, 0.1f), p(0.f, -1.f), p(0.58f, 0.1f), colour, colour, colour);
                paint.ring(p(0.f, 0.3f), s * 0.34f, s * 0.46f, faded(Cream, 0.7f), Pi * 0.55f, Pi * 1.05f);
                break;
            case Icon::Shield:
                paint.convex({p(0.f, -0.95f), p(0.78f, -0.66f), p(0.74f, 0.1f), p(0.45f, 0.6f), p(0.f, 0.95f), p(-0.45f, 0.6f), p(-0.74f, 0.1f), p(-0.78f, -0.66f)}, colour);
                paint.convex({p(0.f, -0.7f), p(0.f, 0.68f), p(-0.32f, 0.42f), p(-0.54f, 0.04f), p(-0.57f, -0.5f)}, faded(Cream, 0.35f));
                break;
            case Icon::Clock:
                paint.ring(c, s * 0.68f, s * 0.92f, colour);
                paint.line(p(0.f, 0.06f), p(0.f, -0.5f), s * 0.17f, colour);
                paint.line(p(-0.05f, 0.f), p(0.42f, 0.2f), s * 0.17f, colour);
                break;
            case Icon::Speed:
                for (float x : {-0.75f, -0.1f})
                    paint.stroke({p(x, -0.7f), p(x + 0.68f, 0.f), p(x, 0.7f)}, s * 0.3f, s * 0.3f, colour);
                break;
            case Icon::Bolt:
                paint.triangle(p(0.2f, -1.f), p(-0.62f, 0.2f), p(0.1f, 0.12f), colour, colour, colour);
                paint.triangle(p(-0.2f, 1.f), p(0.62f, -0.2f), p(-0.1f, -0.12f), colour, colour, colour);
                break;
            case Icon::Pin:
                paint.disc(p(0.f, -0.32f), s * 0.62f, colour);
                paint.triangle(p(-0.56f, -0.08f), p(0.56f, -0.08f), p(0.f, 0.98f), colour, colour, colour);
                paint.disc(p(0.f, -0.32f), s * 0.25f, shade);
                break;
            case Icon::Wrench:
                paint.line(p(-0.62f, 0.62f), p(0.3f, -0.3f), s * 0.34f, colour);
                paint.ring(p(0.42f, -0.42f), s * 0.24f, s * 0.54f, colour, -Pi / 4.f + 0.62f, -Pi / 4.f + 2.f * Pi - 0.62f);
                paint.disc(p(-0.62f, 0.62f), s * 0.24f, colour);
                break;
            case Icon::Person:
                paint.disc(p(0.f, -0.44f), s * 0.42f, colour);
                paint.convex({p(-0.78f, 0.86f), p(-0.66f, 0.36f), p(-0.34f, 0.12f), p(0.34f, 0.12f), p(0.66f, 0.36f), p(0.78f, 0.86f)}, colour);
                break;
            case Icon::Tick:
                paint.stroke({p(-0.66f, 0.04f), p(-0.2f, 0.52f), p(0.7f, -0.5f)}, s * 0.3f, s * 0.3f, colour);
                break;
            case Icon::Tea:
                paint.convex({p(-0.62f, -0.36f), p(0.62f, -0.36f), p(0.44f, 0.92f), p(-0.44f, 0.92f)}, colour);
                paint.convex({p(-0.44f, -0.06f), p(0.44f, -0.06f), p(0.34f, 0.74f), p(-0.34f, 0.74f)}, sf::Color(176, 88, 30));
                for (float x : {-0.24f, 0.24f}) paint.stroke(curve(p(x, -0.5f), p(x + 0.3f, -0.72f), p(x, -1.f)), s * 0.12f, s * 0.04f, colour);
                break;
            case Icon::Camera:
                paint.roundRect(p(-0.92f, -0.44f), {s * 1.84f, s * 1.24f}, s * 0.2f, colour);
                paint.roundRect(p(-0.4f, -0.74f), {s * 0.8f, s * 0.5f}, s * 0.12f, colour);
                paint.disc(p(0.f, 0.18f), s * 0.46f, shade);
                paint.disc(p(0.f, 0.18f), s * 0.28f, faded(Cream, 0.85f));
                break;
            case Icon::Star:
                for (int i = 0; i < 5; ++i) {
                    const float a = -Pi / 2.f + i * Pi * 0.4f;
                    paint.triangle(c, c + onCircle(a) * s, c + onCircle(a + Pi / 5.f) * s * 0.46f, colour, colour, colour);
                    paint.triangle(c, c + onCircle(a) * s, c + onCircle(a - Pi / 5.f) * s * 0.46f, colour, mixed(colour, Cream, 0.45f), mixed(colour, Cream, 0.45f));
                }
                break;
        }
    }

    void landmark(Painter& paint, int mission, Point c, float size, bool bright) {
        const float s = size / 2.f;
        auto tone = [&](sf::Color colour) {      // locked rides look like bare tin
            if (bright) return colour;
            const float grey = 0.3f * colour.r + 0.59f * colour.g + 0.11f * colour.b;
            return mixed(sf::Color(46, 78, 90), sf::Color(120, 146, 152), grey / 255.f);
        };
        auto p = [&](float x, float y) { return c + Point(x * s, y * s); };
        auto box = [&](float x, float y, float w, float h, sf::Color colour) { paint.rect(p(x, y), {w * s, h * s}, tone(colour)); };

        // A round picture with a sunburst, like the ones on a rickshaw's back
        static const sf::Color skies[] = {sf::Color(240, 126, 40), Pink, sf::Color(24, 116, 176), Green, sf::Color(148, 46, 140)};
        paint.disc(c, s, tone(Yellow));
        paint.disc(c, s * 0.93f, tone(RedDeep));
        const sf::Color sky = skies[mission - 1];
        paint.disc(c, s * 0.87f, tone(mixed(sky, Yellow, 0.35f)), tone(sky));
        for (int i = 0; i < 12; ++i)
            paint.triangle(c, c + s * 0.87f * onCircle(Pi * i / 6.f), c + s * 0.87f * onCircle(Pi * (i + 0.5f) / 6.f),
                           faded(tone(Yellow), 0.55f), faded(tone(Yellow), 0.15f), faded(tone(Yellow), 0.15f));
        const sf::Color ink = Night, wall = Cream;
        switch (mission) {
            case 1:     // CSE: a screen with code on it
                paint.roundRect(p(-0.58f, -0.46f), {1.16f * s, 0.78f * s}, 0.09f * s, tone(ink));
                box(-0.49f, -0.37f, 0.98f, 0.60f, sf::Color(16, 92, 112));
                for (int i = 0; i < 4; ++i) box(-0.40f + (i % 2) * 0.12f, -0.29f + i * 0.13f, 0.62f - 0.13f * ((i * 2) % 3), 0.055f, i % 2 ? Yellow : wall);
                box(-0.10f, 0.32f, 0.20f, 0.14f, ink);
                box(-0.34f, 0.44f, 0.68f, 0.08f, ink);
                break;
            case 2:     // Library: an open book
                for (float side : {-1.f, 1.f}) {
                    paint.convex({p(0.f, -0.24f), p(side * 0.34f, -0.40f), p(side * 0.66f, -0.30f), p(side * 0.66f, 0.36f), p(side * 0.34f, 0.26f), p(0.f, 0.44f)}, tone(ink));
                    paint.convex({p(side * 0.02f, -0.20f), p(side * 0.34f, -0.34f), p(side * 0.60f, -0.26f), p(side * 0.60f, 0.28f), p(side * 0.34f, 0.19f), p(side * 0.02f, 0.34f)}, tone(wall));
                    for (int i = 0; i < 3; ++i) paint.line(p(side * 0.12f, -0.10f + i * 0.14f), p(side * 0.50f, -0.17f + i * 0.14f), s * 0.035f, tone(Red));
                }
                break;
            case 3:     // Shaheed Minar in front of the red sun
                paint.disc(p(0.f, -0.10f), s * 0.42f, tone(Red));
                minar(paint, p(0.f, 0.50f), size * 0.50f, tone(wall));
                break;
            case 4:     // Hall: a house with lit windows
                box(-0.52f, -0.34f, 1.04f, 0.86f, wall);
                box(-0.60f, -0.44f, 1.20f, 0.13f, Red);
                for (int row = 0; row < 2; ++row)
                    for (int i = 0; i < 3; ++i) box(-0.41f + i * 0.31f, -0.20f + row * 0.27f, 0.20f, 0.17f, sf::Color(16, 92, 112));
                box(-0.10f, 0.30f, 0.20f, 0.22f, ink);
                break;
            default:    // Main gate
                box(-0.62f, -0.30f, 0.24f, 0.82f, wall);
                box(0.38f, -0.30f, 0.24f, 0.82f, wall);
                box(-0.70f, -0.46f, 1.40f, 0.20f, Red);
                box(-0.62f, -0.41f, 1.24f, 0.09f, Yellow);
                paint.ring(p(0.f, 0.14f), s * 0.36f, s * 0.42f, tone(wall), Pi, 2.f * Pi);
                for (int i = 0; i < 5; ++i) box(-0.30f + i * 0.135f, 0.14f, 0.05f, 0.38f, ink);
                break;
        }
    }

    void petalRain(sf::RenderTarget& target, float time) {
        Painter paint;
        const Point size = target.getView().getSize();
        const sf::Color colours[] = {Yellow, sf::Color(255, 140, 30), Pink, Cream};
        for (int i = 0; i < 70; ++i) {
            const float lane = std::fmod(i * 0.6180339f, 1.f), speed = size.y * (0.20f + 0.14f * std::fmod(i * 0.37f, 1.f));
            const float y = time * speed - size.y * 0.9f * std::fmod(i * 0.7548776f, 1.f) - 20.f;
            if (y < -20.f || y > size.y + 20.f) continue;
            const Point at(size.x * lane + 26.f * std::sin(time * 1.7f + i), y);
            paint.petal(at, time * (i % 2 ? 1.6f : -1.3f) + i, 17.f, 9.f, mixed(colours[i % 4], RedDeep, 0.3f), colours[i % 4]);
        }
        paint.draw(target);
    }
}
}
