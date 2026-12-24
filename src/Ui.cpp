#include "../include/Ui.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace KUET {
namespace Ui {

    namespace {
        // Created on first use: an sf::Texture needs an OpenGL context, which
        // does not exist yet while global objects are being constructed.
        sf::Texture& globalBgTex() {
            static sf::Texture tex;
            return tex;
        }
        bool isGlobalBgLoaded = false;
        bool hasTriedLoadingBg = false;

        struct Particle {
            float x, y, radius, speedX, speedY, phase;
            sf::Color color;
        };

        std::vector<Particle> particles;
        bool particlesInit = false;

        void initParticles(float w, float h) {
            if (particlesInit) return;
            std::srand(1337);
            for (int i = 0; i < 60; ++i) {
                Particle p;
                p.x = (float)(std::rand() % (int)w);
                p.y = (float)(std::rand() % (int)h);
                p.radius = 1.0f + (float)(std::rand() % 30) / 20.f;
                p.speedX = ((float)(std::rand() % 200) / 100.f - 1.f) * 20.f;
                p.speedY = ((float)(std::rand() % 200) / 100.f - 1.f) * 20.f;
                p.phase = (float)(std::rand() % 628) / 100.f;
                int c = std::rand() % 4;
                if (c == 0) p.color = UIPalette::NeonPink;
                else if (c == 1) p.color = UIPalette::NeonCyan2;
                else if (c == 2) p.color = UIPalette::NeonCyan;
                else p.color = UIPalette::NeonGold;
                particles.push_back(p);
            }
            particlesInit = true;
        }

        float maxZoom = 1.f;

        sf::Color brighten(sf::Color c, int amount) {
            auto channel = [amount](std::uint8_t v) {
                return (std::uint8_t)std::clamp((int)v + amount, 0, 255);
            };
            return sf::Color(channel(c.r), channel(c.g), channel(c.b), c.a);
        }
    }

    // ===================== Mouse =====================

    void Hotspots::clear() { areas.clear(); }

    void Hotspots::add(int id, const sf::FloatRect& area) { areas.push_back({id, area}); }

    int Hotspots::at(sf::Vector2f point) const {
        // Later areas are drawn on top of earlier ones
        for (auto it = areas.rbegin(); it != areas.rend(); ++it)
            if (it->rect.contains(point)) return it->id;
        return None;
    }

    int Hotspots::hovered() const { return mouseInside ? at(mouse) : None; }

    bool Hotspots::contains(const sf::FloatRect& area) const { return mouseInside && area.contains(mouse); }

    int Hotspots::handle(const sf::Event& event) {
        if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
            mouse = sf::Vector2f(moved->position);
            mouseInside = true;
        } else if (event.is<sf::Event::MouseLeft>()) {
            mouseInside = false;
        } else if (const auto* down = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (down->button != sf::Mouse::Button::Left) return None;
            mouse = sf::Vector2f(down->position);
            mouseInside = true;
            pressedId = at(mouse);
        } else if (const auto* up = event.getIf<sf::Event::MouseButtonReleased>()) {
            if (up->button != sf::Mouse::Button::Left) return None;
            mouse = sf::Vector2f(up->position);
            const int id = pressedId;
            pressedId = None;
            if (id != None && at(mouse) == id) return id;
        }
        return None;
    }

    sf::Event toView(const sf::Event& event, const sf::RenderTarget& target, const sf::View& view) {
        auto map = [&](sf::Vector2i pixel) {
            return sf::Vector2i(target.mapPixelToCoords(pixel, view));
        };
        if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
            return sf::Event::MouseMoved{map(moved->position)};
        if (const auto* down = event.getIf<sf::Event::MouseButtonPressed>())
            return sf::Event::MouseButtonPressed{down->button, map(down->position)};
        if (const auto* up = event.getIf<sf::Event::MouseButtonReleased>())
            return sf::Event::MouseButtonReleased{up->button, map(up->position)};
        return event;
    }

    // ===================== Layout =====================

    void setMaxZoom(float zoom) { maxZoom = std::max(1.f, zoom); }

    sf::View fitView(sf::Vector2u window, sf::Vector2f needed) {
        const sf::Vector2f size(std::max(1u, window.x), std::max(1u, window.y));
        const float scale = std::max({1.f / maxZoom, needed.x / size.x, needed.y / size.y});
        // Whole numbers keep lines and text sharp in windows that need no scaling
        const sf::Vector2f shown(std::round(size.x * scale), std::round(size.y * scale));
        return sf::View(sf::FloatRect(sf::Vector2f(0.f, 0.f), shown));
    }

    // ===================== Drawing =====================

    void drawAnimatedNeonBackground(sf::RenderWindow& window, float anim, bool moving) {
        const sf::Vector2f ws = window.getView().getSize();
        const float w = ws.x, h = ws.y;

        // 1. Translucent base so the photo backdrop (background.png) shows through,
        //    but a darkened neon tint keeps UI panels readable when no photo is present.
        sf::RectangleShape base(sf::Vector2f(w, h));
        base.setFillColor(sf::Color(7, 9, 19, isGlobalBgLoaded ? 120 : 235));
        window.draw(base);

        // 2. Radial-ish glow blobs for a city-light feel
        auto drawGlow = [&](float gx, float gy, float gr, sf::Color col) {
            sf::CircleShape c(gr);
            c.setPosition(sf::Vector2f(gx - gr, gy - gr));
            c.setFillColor(sf::Color(col.r, col.g, col.b, 60));
            window.draw(c);
            sf::CircleShape c2(gr * 0.5f);
            c2.setPosition(sf::Vector2f(gx - gr * 0.5f, gy - gr * 0.5f));
            c2.setFillColor(sf::Color(col.r, col.g, col.b, 90));
            window.draw(c2);
        };
        // Static city neon blobs (from image mood)
        drawGlow(w * 0.12f, h * 0.2f, w * 0.10f, UIPalette::NeonCyan);
        drawGlow(w * 0.85f, h * 0.15f, w * 0.12f, UIPalette::NeonPink);
        drawGlow(w * 0.9f, h * 0.8f, w * 0.14f, UIPalette::NeonGold);
        drawGlow(w * 0.08f, h * 0.9f, w * 0.11f, UIPalette::NeonPink2);

        // 3. Animated horizontal light streaks (city light trails)
        for (int i = 0; i < 6 && moving; ++i) {
            float y = h * (0.15f + i * 0.14f);
            float xoff = anim * (40.f + i * 15.f);
            float len = w * 0.18f;
            sf::RectangleShape streak(sf::Vector2f(len, 1.5f));
            streak.setFillColor(sf::Color(190, 200, 230, 70));
            streak.setPosition(sf::Vector2f(fmod(xoff, w + len) - len, y));
            window.draw(streak);
        }

        // 4. Floating neon particles
        initParticles(w, h);
        for (auto& p : particles) {
            if (moving) {
                p.x += p.speedX * 0.016f;
                p.y += p.speedY * 0.016f;
                if (p.x < 0) p.x = w;
                if (p.x > w) p.x = 0;
                if (p.y < 0) p.y = h;
                if (p.y > h) p.y = 0;
            }
            float tw = 0.5f + 0.5f * std::sin(p.phase + anim * 2.0f);
            float alpha = 90.f + 120.f * tw;
            sf::CircleShape dot(p.radius);
            dot.setFillColor(sf::Color(p.color.r, p.color.g, p.color.b, (std::uint8_t)alpha));
            dot.setPosition(sf::Vector2f(p.x, p.y));
            window.draw(dot);
        }

        // 5. Darkening vignette at edges for depth
        sf::RectangleShape vign(sf::Vector2f(w, h));
        vign.setFillColor(sf::Color(3, 1, 6, 110));
        window.draw(vign);
    }

    void drawBackground(sf::RenderWindow& window, float anim) {
        // Use the actual background.png as the photo backdrop, then layer neon on top
        if (!hasTriedLoadingBg) {
            if (globalBgTex().loadFromFile("background.png")) {
                globalBgTex().setSmooth(true);
                isGlobalBgLoaded = true;
            }
            hasTriedLoadingBg = true;
        }

        if (isGlobalBgLoaded) {
            sf::Sprite bgSprite(globalBgTex());
            sf::Vector2u texSize = globalBgTex().getSize();
            const sf::Vector2f winSize = window.getView().getSize();
            if (texSize.x > 0 && texSize.y > 0) {
                bgSprite.setScale(sf::Vector2f(winSize.x / texSize.x, winSize.y / texSize.y));
            }
            window.draw(bgSprite);

            // Slight dark overlay so UI pops over the photo
            sf::RectangleShape overlay(winSize);
            overlay.setFillColor(sf::Color(7, 9, 19, 70));
            window.draw(overlay);
        } else {
            drawAnimatedNeonBackground(window, anim, false);
        }
    }

    void drawNeonPanel(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                       sf::Color glowColor) {
        // Glass body
        sf::RectangleShape body(size);
        body.setFillColor(sf::Color(10, 16, 28, 215));
        body.setPosition(pos);
        window.draw(body);

        // Neon border (double-layered glow)
        sf::RectangleShape border(size);
        border.setFillColor(sf::Color::Transparent);
        border.setOutlineThickness(1.5f);
        border.setOutlineColor(sf::Color(glowColor.r, glowColor.g, glowColor.b, 160));
        border.setPosition(pos);
        window.draw(border);

        sf::RectangleShape outerGlow(size + sf::Vector2f(6, 6));
        outerGlow.setFillColor(sf::Color::Transparent);
        outerGlow.setOutlineThickness(1.f);
        outerGlow.setOutlineColor(sf::Color(glowColor.r, glowColor.g, glowColor.b, 50));
        outerGlow.setPosition(pos - sf::Vector2f(3, 3));
        window.draw(outerGlow);

        // Glowing top accent bar
        sf::RectangleShape accent(sf::Vector2f(size.x, 3.f));
        accent.setFillColor(glowColor);
        accent.setPosition(sf::Vector2f(pos.x, pos.y));
        window.draw(accent);
    }

    void drawNeonInput(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                       bool focused, const std::string& label, const sf::Font& font) {
        sf::Text lbl(font, label, 13);
        lbl.setFillColor(focused ? UIPalette::NeonCyan2 : sf::Color(160, 175, 205));
        lbl.setStyle(sf::Text::Bold);
        lbl.setPosition(sf::Vector2f(pos.x, pos.y - 21.f));
        window.draw(lbl);

        sf::Color body = focused ? sf::Color(18, 28, 48, 225) : sf::Color(12, 20, 36, 210);
        sf::Color border = focused ? UIPalette::NeonCyan2 : sf::Color(90, 110, 150);

        sf::RectangleShape box(size);
        box.setFillColor(body);
        box.setPosition(pos);
        window.draw(box);

        sf::RectangleShape outline(size + sf::Vector2f(2, 2));
        outline.setFillColor(sf::Color::Transparent);
        outline.setOutlineThickness(focused ? 2.f : 1.f);
        outline.setOutlineColor(sf::Color(border.r, border.g, border.b, 200));
        outline.setPosition(pos - sf::Vector2f(1, 1));
        window.draw(outline);
    }

    void drawNeonButton(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                        const std::string& text, const sf::Font& font, sf::Color base, float anim,
                        bool hover, bool pressed) {
        float pulse = 0.5f + 0.5f * std::sin(anim * 3.0f);
        sf::Color baseBright = brighten(base, (int)(25 * pulse) + (pressed ? -45 : hover ? 35 : 0));

        // Outer glow
        sf::RectangleShape halo(size + sf::Vector2f(8, 8));
        halo.setFillColor(sf::Color::Transparent);
        halo.setOutlineThickness(2.f);
        halo.setOutlineColor(sf::Color(base.r, base.g, base.b, (std::uint8_t)(60 + 60 * pulse)));
        halo.setPosition(pos - sf::Vector2f(4, 4));
        window.draw(halo);

        sf::RectangleShape btn(size);
        btn.setFillColor(baseBright);
        btn.setPosition(pos);
        window.draw(btn);

        sf::RectangleShape outline(size);
        outline.setFillColor(sf::Color::Transparent);
        outline.setOutlineThickness(hover ? 2.5f : 1.5f);
        outline.setOutlineColor(sf::Color(255, 255, 255, hover ? 230 : 90));
        outline.setPosition(pos);
        window.draw(outline);

        sf::Text lbl(font, text, 16);
        lbl.setStyle(sf::Text::Bold);
        lbl.setFillColor(sf::Color::White);
        sf::FloatRect tb = lbl.getLocalBounds();
        lbl.setOrigin(sf::Vector2f(tb.position.x + tb.size.x / 2.f, tb.position.y + tb.size.y / 2.f));
        lbl.setPosition(sf::Vector2f(pos.x + size.x / 2.f, pos.y + size.y / 2.f + (pressed ? 2.f : 0.f)));
        window.draw(lbl);
    }

    void button(sf::RenderWindow& window, Hotspots& spots, int id, const sf::Vector2f& pos,
                const sf::Vector2f& size, const std::string& text, const sf::Font& font,
                sf::Color base, float anim) {
        const sf::FloatRect area(pos, size);
        spots.add(id, area);
        const bool hover = spots.contains(area);
        drawNeonButton(window, pos, size, text, font, base, anim, hover, hover && spots.isPressed(id));
    }

    sf::FloatRect drawCentered(sf::RenderWindow& window, const sf::Font& font, const std::string& text,
                               unsigned int size, sf::Color color, float x, float y, bool bold) {
        sf::Text t(font, text, size);
        if (bold) t.setStyle(sf::Text::Bold);
        t.setFillColor(color);
        const sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(sf::Vector2f(b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f));
        t.setPosition(sf::Vector2f(x, y));
        window.draw(t);
        return t.getGlobalBounds();
    }

    sf::FloatRect drawStatusPill(sf::RenderWindow& window, const sf::Font& font, const std::string& text,
                                 sf::Color color, float x, float y, bool centered) {
        const float h = 28.f, r = h / 2.f;
        sf::Text label(font, text, 13);
        label.setStyle(sf::Text::Bold);
        label.setFillColor(color);
        const float w = label.getLocalBounds().size.x + 44.f;
        const sf::Vector2f pos(centered ? std::round(x - w / 2.f) : x, y);

        const sf::Color body(color.r / 5, color.g / 5, color.b / 5);
        sf::CircleShape cap(r);
        cap.setFillColor(body);
        for (float left : {pos.x, pos.x + w - h}) {
            cap.setPosition(sf::Vector2f(left, pos.y));
            window.draw(cap);
        }
        sf::RectangleShape middle(sf::Vector2f(w - h, h));
        middle.setFillColor(body);
        middle.setPosition(sf::Vector2f(pos.x + r, pos.y));
        window.draw(middle);

        sf::CircleShape dot(4.f);
        dot.setFillColor(color);
        dot.setPosition(sf::Vector2f(pos.x + 14.f, pos.y + r - 4.f));
        window.draw(dot);
        label.setPosition(sf::Vector2f(pos.x + 28.f, pos.y + 6.f));
        window.draw(label);
        return sf::FloatRect(pos, sf::Vector2f(w, h));
    }

    void drawNeonCard(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                      sf::Color accent) {
        sf::RectangleShape body(size);
        body.setFillColor(sf::Color(12, 20, 34, 215));
        body.setPosition(pos);
        window.draw(body);

        sf::RectangleShape outline(size);
        outline.setFillColor(sf::Color::Transparent);
        outline.setOutlineThickness(1.5f);
        outline.setOutlineColor(sf::Color(accent.r, accent.g, accent.b, 140));
        outline.setPosition(pos);
        window.draw(outline);

        sf::RectangleShape accentBar(sf::Vector2f(size.x, 3.f));
        accentBar.setFillColor(accent);
        accentBar.setPosition(sf::Vector2f(pos.x, pos.y));
        window.draw(accentBar);
    }

} // namespace Ui
} // namespace KUET
