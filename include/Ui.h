#ifndef UI_H
#define UI_H

#include <SFML/Graphics.hpp>
#include <string>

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
        void drawBackground(sf::RenderWindow& window, float anim = 0.f);
        void drawAnimatedNeonBackground(sf::RenderWindow& window, float anim, bool moving);
        void drawNeonPanel(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                           sf::Color glowColor);
        void drawNeonInput(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                           bool focused, const std::string& label, const sf::Font& font);
        void drawNeonButton(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                            const std::string& text, const sf::Font& font, sf::Color base, float anim = 0.f);
        void drawNeonCard(sf::RenderWindow& window, const sf::Vector2f& pos, const sf::Vector2f& size,
                          sf::Color accent);
    }

}

#endif
