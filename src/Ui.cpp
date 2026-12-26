#include "../include/Ui.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>

namespace KUET {
namespace Ui {

    float pixelRatio = 1.f;
    bool showKeys = true;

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

    sf::View fitView(sf::Vector2u window, sf::Vector2f needed) {
        const sf::Vector2f size(std::max(1u, window.x), std::max(1u, window.y));
        const float fits = std::max(needed.x / size.x, needed.y / size.y);
        // Menus fill at least four fifths of a very large window
        const float scale = fits < 0.8f ? fits / 0.8f : std::max(1.f, fits);
        // Whole numbers keep lines sharp in windows that need no scaling
        const sf::Vector2f shown(std::round(size.x * scale), std::round(size.y * scale));
        return sf::View(sf::FloatRect(sf::Vector2f(0.f, 0.f), shown));
    }

    sf::View zoomView(sf::Vector2f window, sf::Vector2f needed, float zoom) {
        zoom = std::min({zoom, window.x / needed.x, window.y / needed.y});
        return sf::View(sf::FloatRect(sf::Vector2f(0.f, 0.f), window / zoom));
    }

    // ===================== Text =====================

    namespace {
        // Created on first use: fonts must not outlive or predate SFML's own globals
        std::array<sf::Font, 4>& fonts() {
            static std::array<sf::Font, 4> all;     // Text, Bold, Title and the Bangla lettering
            return all;
        }
        bool hasLettering = false;

        // Screen pixels per unit of the current view: text is drawn at this
        // resolution, so it stays sharp when a menu is scaled
        float sharpness(const sf::RenderTarget& target) {
            return std::max(0.1f, target.getSize().y / target.getView().getSize().y * pixelRatio);
        }

        unsigned int pixelsFor(const sf::RenderTarget& target, float size) {
            return std::max(1u, (unsigned int)std::lround(size * sharpness(target)));
        }

        // Height of the capitals, to centre lines on them
        float capitals(const sf::Font& font, unsigned int size) {
            return -font.getGlyph(U'H', size, false).bounds.position.y;
        }

        struct Outline { float width = 0.f; sf::Color color; };

        sf::FloatRect write(sf::RenderTarget& target, const sf::Font& font, const sf::String& words, float size,
                            sf::Color color, sf::Vector2f at, Align align, Outline outline = {}) {
            const float sharp = sharpness(target);
            const unsigned int pixels = pixelsFor(target, size);
            sf::Text line(font, words, pixels);
            line.setFillColor(color);
            const float width = line.getLocalBounds().size.x;
            const float height = capitals(font, pixels);
            if (outline.width > 0.f) {
                line.setOutlineThickness(outline.width * sharp);
                line.setOutlineColor(outline.color);
            }
            line.setOrigin({align == Align::Left ? 0.f : align == Align::Centre ? std::round(width / 2.f) : width,
                            std::round(pixels - height / 2.f)});
            const float scale = size / pixels;
            line.setScale({scale, scale});
            // On whole pixels
            line.setPosition({std::round(at.x * sharp) / sharp, std::round(at.y * sharp) / sharp});
            target.draw(line);
            const float left = align == Align::Left ? 0.f : align == Align::Centre ? width / 2.f : width;
            return {{at.x - left * scale, at.y - height * scale / 2.f}, {width * scale, height * scale}};
        }
    }

    void loadFonts(const sf::Font& spare) {
        const char* files[] = {"HindSiliguri-Medium.ttf", "HindSiliguri-Bold.ttf", "Shrikhand-Regular.ttf", "RickshawLettering.ttf"};
        for (std::size_t i = 0; i < fonts().size(); ++i) {
            const bool loaded = fonts()[i].openFromFile(std::string("assets/fonts/") + files[i]);
            if (!loaded) {
                std::cerr << "[WARN] Menu font missing: assets/fonts/" << files[i] << "\n";
                fonts()[i] = spare;
            }
            if (i == 3) hasLettering = loaded;
        }
    }

    sf::FloatRect text(sf::RenderTarget& target, Face face, const sf::String& words, float size, sf::Color color,
                       sf::Vector2f at, Align align) {
        return write(target, fonts()[(int)face], words, size, color, at, align);
    }

    float textWidth(const sf::RenderTarget& target, Face face, const sf::String& words, float size) {
        const unsigned int pixels = pixelsFor(target, size);     // letters are a little wider at small sizes
        return sf::Text(fonts()[(int)face], words, pixels).getLocalBounds().size.x * size / pixels;
    }

    sf::FloatRect title(sf::RenderTarget& target, const sf::String& words, float size, sf::Vector2f at, Align align,
                        sf::Color color) {
        const sf::Font& font = fonts()[(int)Face::Title];
        write(target, font, words, size, Enamel::Night, at + sf::Vector2f(size * 0.05f, size * 0.09f), align,
              {size * 0.05f, Enamel::Night});
        return write(target, font, words, size, color, at, align);
    }

    sf::FloatRect lettering(sf::RenderTarget& target, Phrase phrase, float height, sf::Vector2f centre, Align align) {
        if (!hasLettering) return {centre, {0.f, 0.f}};
        const sf::Font& font = fonts()[3];
        const float sharp = sharpness(target);
        const sf::String words((char32_t)(U'\uE000' + (int)phrase));
        const sf::FloatRect shape = font.getGlyph(words[0], 100, false).bounds;
        const unsigned int pixels = std::max(1u, (unsigned int)std::lround(height * 100.f / shape.size.y * sharp));
        sf::Text line(font, words, pixels);
        const sf::FloatRect box = line.getLocalBounds();
        const float across = align == Align::Left ? 0.f : align == Align::Centre ? 0.5f : 1.f;
        line.setOrigin(box.position + sf::Vector2f(box.size.x * across, box.size.y / 2.f));
        line.setScale({1.f / sharp, 1.f / sharp});

        // Like a rickshaw painter: shadow, thick edge, thin light line, then the letters
        auto layer = [&](float edge, sf::Color color, sf::Vector2f shift) {
            line.setFillColor(color);
            line.setOutlineColor(color);
            line.setOutlineThickness(edge * height * sharp);
            line.setPosition(centre + shift * height);
            target.draw(line);
        };
        layer(0.085f, Enamel::Night, {0.035f, 0.075f});
        layer(0.085f, Enamel::Red, {0.f, 0.f});
        layer(0.022f, Enamel::Cream, {0.f, 0.f});
        layer(0.f, Enamel::Yellow, {0.f, 0.f});
        const sf::Vector2f size = box.size / sharp;
        return {centre - sf::Vector2f(size.x * across, size.y / 2.f), size};
    }

    // ===================== Parts =====================

    float buttonFace(sf::RenderTarget& target, sf::Vector2f pos, sf::Vector2f size, Style style, bool hover, bool pressed) {
        using namespace Enamel;
        struct Paint { sf::Color top, bottom, lip, frame; };
        static const Paint paints[] = {
            {sf::Color(238, 52, 56), sf::Color(190, 20, 40), RedDeep, Yellow},
            {sf::Color(30, 116, 138), sf::Color(16, 82, 104), sf::Color(5, 36, 52), sf::Color(124, 206, 214)},
            {sf::Color(120, 24, 52), sf::Color(90, 14, 42), sf::Color(44, 4, 24), sf::Color(232, 128, 140)},
            {sf::Color(44, 74, 86), sf::Color(36, 62, 74), sf::Color(10, 34, 46), sf::Color(88, 122, 132)},
        };
        const Paint& p = paints[(int)style];
        const float light = pressed || style == Style::Off ? 0.f : hover ? 0.16f : 0.f;
        const float lip = std::clamp(size.y * 0.09f, 3.f, 6.f), down = pressed ? lip * 0.7f : 0.f;
        const float radius = std::min(12.f, size.y * 0.26f);
        const sf::Vector2f face(size.x, size.y - lip), at(pos.x, pos.y + down);

        Painter paint;
        paint.roundRect(pos + sf::Vector2f(-2.f, lip), size + sf::Vector2f(4.f, 1.f), radius + 2.f, faded(Night, 0.35f));
        paint.roundRect(pos + sf::Vector2f(0.f, lip), face, radius, p.lip);
        paint.roundRect(at, face, radius, mixed(p.top, Cream, light), mixed(p.bottom, Cream, light));
        paint.roundFrame(at + sf::Vector2f(3.f, 3.f), face - sf::Vector2f(6.f, 6.f), radius - 2.f, hover ? 2.5f : 1.6f,
                         hover && style != Style::Off ? mixed(p.frame, Cream, 0.4f) : p.frame);
        paint.draw(target);
        return down;
    }

    void button(sf::RenderTarget& target, Hotspots& spots, int id, sf::Vector2f pos, sf::Vector2f size,
                const std::string& label, Style style, const std::string& key) {
        const sf::FloatRect area(pos, size);
        spots.add(id, area);
        const bool hover = spots.contains(area);
        const float lip = std::clamp(size.y * 0.09f, 3.f, 6.f);
        const float down = buttonFace(target, pos, size, style, hover, hover && spots.isPressed(id));
        const float letters = label.size() == 1 ? size.y * 0.5f : std::clamp(size.y * 0.36f, 15.f, 24.f);
        const float middle = pos.y + (size.y - lip) / 2.f + down;
        const sf::Color ink = style == Style::Off ? Enamel::Soft : Enamel::Cream;

        const bool hint = showKeys && !key.empty();
        const float keySize = letters * 0.68f, keyWidth = hint ? textWidth(target, Face::Bold, key, keySize) + 14.f : 0.f;
        const float width = textWidth(target, Face::Bold, label, letters) + (hint ? keyWidth + 12.f : 0.f);
        const float left = pos.x + (size.x - width) / 2.f;
        text(target, Face::Bold, label, letters, ink, {left, middle});
        if (hint) {
            const sf::Vector2f chip(keyWidth, keySize * 1.55f), at(left + width - keyWidth, middle - keySize * 0.775f);
            Painter paint;
            paint.roundRect(at, chip, 5.f, faded(Enamel::Night, 0.45f));
            paint.draw(target);
            text(target, Face::Bold, key, keySize, ink, {at.x + keyWidth / 2.f, middle}, Align::Centre);
        }
    }

    void input(sf::RenderTarget& target, sf::Vector2f pos, sf::Vector2f size, bool focused, const std::string& label) {
        using namespace Enamel;
        text(target, Face::Bold, label, 15.f, focused ? Yellow : Soft, {pos.x + 2.f, pos.y - 13.f});
        Painter paint;
        if (focused) paint.roundRect(pos - sf::Vector2f(4.f, 4.f), size + sf::Vector2f(8.f, 8.f), 13.f, faded(Yellow, 0.22f));
        paint.roundRect(pos, size, 10.f, sf::Color(4, 28, 40));
        paint.roundFrame(pos, size, 10.f, focused ? 2.5f : 1.5f, focused ? Yellow : sf::Color(66, 124, 138));
        paint.draw(target);
    }

    void inset(sf::RenderTarget& target, sf::Vector2f pos, sf::Vector2f size, sf::Color frame) {
        Painter paint;
        paint.roundRect(pos, size, 12.f, sf::Color(7, 46, 62), sf::Color(5, 32, 46));
        paint.roundFrame(pos, size, 12.f, 1.6f, frame);
        paint.draw(target);
    }

    sf::FloatRect pill(sf::RenderTarget& target, const std::string& words, sf::Color color, sf::Vector2f at, Align align) {
        const sf::Vector2f size(textWidth(target, Face::Bold, words, 15.f) + 44.f, 30.f);
        const sf::Vector2f pos(align == Align::Left ? at.x : align == Align::Centre ? at.x - size.x / 2.f : at.x - size.x,
                               at.y - size.y / 2.f);
        Painter paint;
        paint.roundRect(pos, size, size.y / 2.f, sf::Color(4, 28, 40));
        paint.roundFrame(pos, size, size.y / 2.f, 1.4f, mixed(color, Enamel::Night, 0.45f));
        paint.disc({pos.x + 17.f, at.y}, 4.5f, color);
        paint.draw(target);
        text(target, Face::Bold, words, 15.f, color, {pos.x + 29.f, at.y});
        return {pos, size};
    }

    sf::FloatRect fact(sf::RenderTarget& target, Art::Icon icon, const std::string& words, float size, sf::Color iconColor,
                       sf::Color textColor, sf::Vector2f at, Align align, Face face) {
        const float picture = size * 1.05f, gap = size * 0.38f;
        const float width = picture + gap + textWidth(target, face, words, size);
        const float left = align == Align::Left ? at.x : align == Align::Centre ? at.x - width / 2.f : at.x - width;
        Painter paint;
        Art::icon(paint, icon, {left + picture / 2.f, at.y}, picture, iconColor);
        paint.draw(target);
        text(target, face, words, size, textColor, {left + picture + gap, at.y});
        return {{left, at.y - picture / 2.f}, {width, picture}};
    }

    void stars(sf::RenderTarget& target, int earned, sf::Vector2f centre, float size) {
        Painter paint;
        for (int i = 0; i < 3; ++i) {
            const sf::Vector2f at = centre + sf::Vector2f((i - 1) * size * 1.15f, 0.f);
            Art::icon(paint, Art::Icon::Star, at + sf::Vector2f(0.f, size * 0.06f), size * 1.12f, faded(Enamel::Night, 0.6f));
            Art::icon(paint, Art::Icon::Star, at, size, i < earned ? Enamel::Yellow : sf::Color(44, 84, 98));
        }
        paint.draw(target);
    }

    void bar(sf::RenderTarget& target, sf::Vector2f pos, sf::Vector2f size, float fraction, sf::Color color) {
        Painter paint;
        const float radius = size.y / 2.f, filled = std::clamp(fraction, 0.f, 1.f) * (size.x - 4.f);
        paint.roundRect(pos, size, radius, sf::Color(3, 22, 33));
        if (filled > 1.f)
            paint.roundRect(pos + sf::Vector2f(2.f, 2.f), {std::max(filled, size.y - 4.f), size.y - 4.f}, radius - 2.f,
                            mixed(color, Enamel::Cream, 0.25f), color);
        paint.roundFrame(pos, size, radius, 1.2f, sf::Color(66, 124, 138));
        paint.draw(target);
    }

    void veil(sf::RenderTarget& target, float strength) {
        Painter paint;
        paint.rect({0.f, 0.f}, target.getView().getSize(), faded(Enamel::Night, strength));
        paint.draw(target);
    }

} // namespace Ui
} // namespace KUET
