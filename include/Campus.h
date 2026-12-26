#ifndef CAMPUS_H
#define CAMPUS_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

namespace KUET {

// Campus building geometry shared by the game world and the custom-mission builder
struct CampusBuilding {
    std::string name;
    float x, y, width, height;
    sf::Color color;
    sf::Color roofColor;
    bool hasChimney;
};

// Road network segment (must match the roads drawn in the render loop)
struct CampusRoad {
    float x, y, width, height;
    bool isVertical;
};

struct CampusPond {
    float x, y, width, height;
    std::string label;
};

// Single source of truth for the KUET campus map layout
std::vector<CampusBuilding> buildCampusBuildings();
std::vector<CampusRoad>     buildCampusRoads();
std::vector<CampusPond>     buildCampusPonds();

const sf::Vector2f CampusSize(2000.f, 1500.f);    // the whole map, in world units

// Everything that stops the rickshaw: water, except under a road, and all buildings
// but the gates, the library and the open plazas, which can be driven through
std::vector<sf::FloatRect>  buildCampusWalls();

}

#endif