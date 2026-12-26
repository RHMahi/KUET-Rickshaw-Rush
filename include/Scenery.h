#ifndef SCENERY_H
#define SCENERY_H

#include "SpecialMissions.h"
#include <SFML/Graphics.hpp>
#include <vector>

namespace KUET {

    // What a special ride adds to the campus. The three layers are drawn in this
    // order, in world coordinates, with the camera's view set on the target.
    namespace Scenery {
        // On the road: potholes, speed breakers and puddles, and the places of the ride
        void ground(sf::RenderTarget& target, const SpecialMission& ride, const Rickshaw& player, float time);
        // Over the campus but under the people: a rainy sky, or the night with its lamps
        void light(sf::RenderTarget& target, const SpecialMission& ride, const Rickshaw& player,
                   const std::vector<sf::Vector2f>& lamps);
        // Over everything: rain, the tea on the seat, name tags and the camera's flash
        void air(sf::RenderTarget& target, const SpecialMission& ride, const Rickshaw& player, float time);

        // How dark a point of the campus is at night: 0 = lit, 1 = pitch black
        float darknessAt(sf::Vector2f point, const Rickshaw& player, const std::vector<sf::Vector2f>& lamps, float lampLight);
    }
}

#endif
