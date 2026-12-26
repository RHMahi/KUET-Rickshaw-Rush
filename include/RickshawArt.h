#ifndef RICKSHAW_ART_H
#define RICKSHAW_ART_H

#include "Painter.h"

namespace KUET {

    // The enamel paints of a Dhaka rickshaw
    namespace Enamel {
        const sf::Color Night    (7, 26, 41);
        const sf::Color PlateDeep(8, 43, 59);
        const sf::Color Plate    (13, 66, 84);
        const sf::Color PlateHigh(24, 98, 117);
        const sf::Color Red      (214, 32, 44);
        const sf::Color RedDeep  (128, 12, 30);
        const sf::Color Yellow   (255, 200, 44);
        const sf::Color Gold     (226, 150, 28);
        const sf::Color Pink     (236, 54, 128);
        const sf::Color Green    (34, 166, 92);
        const sf::Color Sky      (66, 190, 212);
        const sf::Color Cream    (255, 243, 214);
        const sf::Color Soft     (171, 203, 205);    // quiet text on a plate
        const sf::Color Warning  (255, 158, 140);
    }

    // Rickshaw painting, drawn from code like everything else in the game
    namespace Art {
        enum class Icon { Coin, Cup, Lock, Drop, Shield, Clock, Speed, Bolt, Pin, Wrench, Person, Tick, Tea, Camera, Star };

        // Sunset over the campus pond. Peacocks stand on both sides when the
        // screen's content leaves them room.
        void backdrop(sf::RenderTarget& target, float time, float contentWidth);
        // The neon rickshaw in the rain, behind the login. The middle of the picture has
        // no detail, so it goes behind "plate". Falls back to backdrop() without its file.
        void neonRickshaw(sf::RenderTarget& target, float time, const sf::FloatRect& plate);
        // The scalloped edge of a rickshaw hood, hanging from the top of the screen
        void valance(sf::RenderTarget& target, float time);
        // A painted tin plate with a border of lotus petals
        void plate(sf::RenderTarget& target, sf::Vector2f pos, sf::Vector2f size);
        constexpr float PlateBorder = 16.f;

        void lotus(Painter& paint, sf::Vector2f base, float size, sf::Color colour);
        void peacock(Painter& paint, float size);      // feet at (0, 0), looking right
        void icon(Painter& paint, Icon icon, sf::Vector2f centre, float size, sf::Color colour);
        // Where mission 1-5 ends: computer lab, library, Shaheed Minar, hall, main gate
        void landmark(Painter& paint, int mission, sf::Vector2f centre, float size, bool bright);
        // Marigold petals raining down; time counts from the start of the party
        void petalRain(sf::RenderTarget& target, float time);
    }
}

#endif
