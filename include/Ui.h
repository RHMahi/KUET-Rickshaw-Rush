#ifndef UI_H
#define UI_H

#include "RickshawArt.h"
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

namespace KUET {

    // The look and the mouse handling shared by all menus and panels: painted
    // plates, enamel buttons and hand lettering, like the back of a rickshaw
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

        // A view for a menu that needs at least this much room. Smaller windows
        // shrink the menu until all of it fits; very large ones enlarge it.
        sf::View fitView(sf::Vector2u window, sf::Vector2f needed);
        // The same for a panel over a mission, enlarged `zoom` times where it fits
        sf::View zoomView(sf::Vector2f window, sf::Vector2f needed, float zoom);

        // ---- Text ----

        enum class Face { Text, Bold, Title };
        enum class Align { Left, Centre, Right };
        // Painted Bangla words. RickshawLettering.ttf holds one picture for each,
        // in this order (see tools/make_lettering.py).
        enum class Phrase { Logo, Blessing, LetsGo, Garage, OwnRoute, ShortStop, WellDone, OhNo, HowToDrive,
                            Specials, SpecialRide1, SpecialRide6 = SpecialRide1 + 5 };

        // Reads the menu fonts. Where one is missing, `spare` takes its place and
        // the Bangla words are left out.
        void loadFonts(const sf::Font& spare);

        extern float pixelRatio;    // screen pixels per window pixel, above 1 on phones in the web version
        extern bool showKeys;       // name the key on each button? Pointless on a phone

        // Draws one line; y is the middle of its capitals. Returns the area it covers.
        sf::FloatRect text(sf::RenderTarget& target, Face face, const sf::String& words, float size, sf::Color color,
                           sf::Vector2f at, Align align = Align::Left);
        float textWidth(const sf::RenderTarget& target, Face face, const sf::String& words, float size);
        // A sign painter's title: raised letters with a dark edge
        sf::FloatRect title(sf::RenderTarget& target, const sf::String& words, float size, sf::Vector2f at,
                            Align align = Align::Centre, sf::Color color = Enamel::Yellow);
        // A Bangla phrase, `height` tall, its middle at `centre`; returns the area it covers
        sf::FloatRect lettering(sf::RenderTarget& target, Phrase phrase, float height, sf::Vector2f centre,
                                Align align = Align::Centre);

        // ---- Parts ----

        enum class Style { Primary, Plain, Danger, Off };   // Off: can't do anything yet

        // Draws a button and makes it clickable; `key` is shown as a hint
        void button(sf::RenderTarget& target, Hotspots& spots, int id, sf::Vector2f pos, sf::Vector2f size,
                    const std::string& label, Style style, const std::string& key = "");
        // The enamel under a button, for buttons with a drawing on them.
        // Returns how far down it is pressed.
        float buttonFace(sf::RenderTarget& target, sf::Vector2f pos, sf::Vector2f size, Style style,
                         bool hover = false, bool pressed = false);
        void input(sf::RenderTarget& target, sf::Vector2f pos, sf::Vector2f size, bool focused, const std::string& label);
        // A darker, framed area on a plate
        void inset(sf::RenderTarget& target, sf::Vector2f pos, sf::Vector2f size, sf::Color frame);
        // Rounded label with a coloured dot
        sf::FloatRect pill(sf::RenderTarget& target, const std::string& words, sf::Color color, sf::Vector2f at,
                           Align align);
        // Icon with a value next to it; returns the area it covers
        sf::FloatRect fact(sf::RenderTarget& target, Art::Icon icon, const std::string& words, float size,
                           sf::Color iconColor, sf::Color textColor, sf::Vector2f at, Align align = Align::Left,
                           Face face = Face::Bold);
        // A row of three stars, the earned ones golden
        void stars(sf::RenderTarget& target, int earned, sf::Vector2f centre, float size);
        void bar(sf::RenderTarget& target, sf::Vector2f pos, sf::Vector2f size, float fraction, sf::Color color);
        // Darkens the game behind a panel
        void veil(sf::RenderTarget& target, float strength);
    }

}

#endif
