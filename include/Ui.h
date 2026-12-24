#ifndef UI_H
#define UI_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

namespace KUET {

    // Neon cyberpunk palette (matches background.png night-scene colors)
    namespace UIPalette {
        const sf::Color DeepBg   (13, 35, 47);   // deep teal
        const sf::Color Deepest  (7, 9, 19);     // near black indigo
        const sf::Color NeonPink (247, 54, 152);
        const sf::Color NeonPink2(243, 55, 241);
        const sf::Color NeonCyan (48, 144, 199);
        const sf::Color NeonCyan2(0, 229, 255);
        const sf::Color NeonGold (233, 150, 104);
        const sf::Color TextMain (246, 224, 252);
        const sf::Color TextSub  (190, 198, 222);
    }

    // Neon panels, inputs and buttons shared by the menu screens
    namespace Ui {

        // ---- Mouse ----

        // The clickable areas of one screen. The screen adds an area for each
        // button while drawing it, so what can be clicked always matches what is
        // shown. A click counts when the button goes down and up on the same area.
        class Hotspots {
        public:
            static constexpr int None = -1;

            void clear();                              // call before drawing a new frame
            void add(int id, const sf::FloatRect& area);

            // Feeds in an event; returns the id of the area just clicked, or None
            int handle(const sf::Event& event);

            int hovered() const;                       // area under the mouse, or None
            bool contains(const sf::FloatRect& area) const;    // is the mouse over it?
            bool isPressed(int id) const { return pressedId == id && id != None; }
            sf::Vector2f mousePosition() const { return mouse; }

        private:
            struct Area { int id; sf::FloatRect rect; };
            std::vector<Area> areas;
            sf::Vector2f mouse;
            bool mouseInside = false;
            int pressedId = None;

            int at(sf::Vector2f point) const;
        };

        // The same event with its mouse position converted from window pixels to
        // the coordinates of the view the screen is drawn in
        sf::Event toView(const sf::Event& event, const sf::RenderTarget& target, const sf::View& view);

        // ---- Layout ----

        // A view for a menu that needs at least this much room. Large windows show
        // the menu at its normal size; smaller ones shrink it until all of it fits.
        sf::View fitView(sf::Vector2u window, sf::Vector2f needed);

        // How far fitView may enlarge a menu to fill the window (1 = never). The
        // browser version shows the whole picture scaled down and uses this to
        // keep the menus readable.
        void setMaxZoom(float zoom);

        // ---- Drawing ----

        void drawBackground(sf::RenderWindow& window, float anim = 0.f);
        void drawAnimatedNeonBackground(sf::RenderWindow& window, float anim, bool moving);
        void drawNeonPanel(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                           sf::Color glowColor);
        void drawNeonInput(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                           bool focused, const std::string& label, const sf::Font& font);
        void drawNeonButton(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                            const std::string& text, const sf::Font& font, sf::Color base, float anim = 0.f,
                            bool hover = false, bool pressed = false);
        // Draws a button and makes it clickable
        void button(sf::RenderWindow& window, Hotspots& spots, int id, const sf::Vector2f& pos,
                    const sf::Vector2f& size, const std::string& text, const sf::Font& font,
                    sf::Color base, float anim = 0.f);
        // Draws a line of text centred on (x, y) and returns the area it covers
        sf::FloatRect drawCentered(sf::RenderWindow& window, const sf::Font& font, const std::string& text,
                                   unsigned int size, sf::Color color, float x, float y, bool bold = false);
        // Small rounded label with a coloured dot; returns the area it covers
        sf::FloatRect drawStatusPill(sf::RenderWindow& window, const sf::Font& font, const std::string& text,
                                     sf::Color color, float x, float y, bool centered);
        void drawNeonCard(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                          sf::Color accent);
    }

}

#endif
