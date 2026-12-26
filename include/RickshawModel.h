#ifndef RICKSHAW_MODEL_H
#define RICKSHAW_MODEL_H

#include <SFML/Graphics.hpp>

namespace KUET {

// Everything the drawing needs to know about the rickshaw in one frame.
// Angles are in radians; heading 0 points right and grows clockwise on screen.
struct RickshawPose {
    sf::Vector2f position;      // ground point the rickshaw turns around
    float heading   = 0.f;
    float steer     = 0.f;      // front wheel, + = to the driver's right
    float wheelTurn = 0.f;      // how far the wheels have rolled
    float pedalTurn = 0.f;
    float pitch     = 0.f;      // + = nose up
    float roll      = 0.f;      // + = leaning to the driver's right
    float lift      = 0.f;      // body height on its springs
    float effort    = 0.f;      // 0 = sitting back, 1 = standing on the pedals
    bool  passenger = false;    // someone on the back seat
    float hoodFold  = 0.f;      // 0 = hood up, 1 = folded back
    float lamp      = 0.f;      // headlight strength, 0 to 1

    sf::Color body, hood, trim;

    void paint(int index);      // one of the garage's five paints
};

// Draws a three-wheeled cycle rickshaw with its driver. The parts are placed in 3D
// and projected onto the map, so it looks right from every heading.
void drawRickshaw(sf::RenderTarget& target, const RickshawPose& pose);

}

#endif
