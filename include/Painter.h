#ifndef PAINTER_H
#define PAINTER_H

#include <SFML/Graphics.hpp>
#include <vector>

namespace KUET {

    // Collects flat and shaded shapes and draws them all in one go. The menus'
    // rickshaw art is made of these.
    class Painter {
    public:
        sf::Transform at;     // applied to every shape added from now on

        void triangle(sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, sf::Color ca, sf::Color cb, sf::Color cc);
        void quad(sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, sf::Vector2f d, sf::Color ab, sf::Color cd);
        void rect(sf::Vector2f pos, sf::Vector2f size, sf::Color top, sf::Color bottom);
        void rect(sf::Vector2f pos, sf::Vector2f size, sf::Color color) { rect(pos, size, color, color); }
        void roundRect(sf::Vector2f pos, sf::Vector2f size, float radius, sf::Color top, sf::Color bottom);
        void roundRect(sf::Vector2f pos, sf::Vector2f size, float radius, sf::Color color) {
            roundRect(pos, size, radius, color, color);
        }
        // An outline inside the edge of the same rounded rectangle
        void roundFrame(sf::Vector2f pos, sf::Vector2f size, float radius, float width, sf::Color color);
        void ellipse(sf::Vector2f centre, sf::Vector2f radii, sf::Color middle, sf::Color rim);
        void disc(sf::Vector2f centre, float radius, sf::Color middle, sf::Color rim) {
            ellipse(centre, {radius, radius}, middle, rim);
        }
        void disc(sf::Vector2f centre, float radius, sf::Color color) { disc(centre, radius, color, color); }
        // A band between two radii; angles in radians, clockwise from the right
        void ring(sf::Vector2f centre, float inner, float outer, sf::Color color, float from = 0.f, float to = 6.2831853f);
        // A pointed petal growing from `base`; `angle` is the way it points
        void petal(sf::Vector2f base, float angle, float length, float width, sf::Color atBase, sf::Color atTip);
        // Petals around a centre, with an eye in the middle
        void flower(sf::Vector2f centre, float radius, int petals, sf::Color inner, sf::Color outer, sf::Color eye,
                    float turn = 0.f);
        // Any outline without dents
        void convex(const std::vector<sf::Vector2f>& points, sf::Color color) { convex(points, color, color); }
        void convex(const std::vector<sf::Vector2f>& points, sf::Color top, sf::Color bottom);
        // A brush stroke through the points, `from` wide at the start and `to` at the end
        void stroke(const std::vector<sf::Vector2f>& points, float from, float to, sf::Color color);
        void line(sf::Vector2f a, sf::Vector2f b, float width, sf::Color color) { stroke({a, b}, width, width, color); }

        void draw(sf::RenderTarget& target, const sf::RenderStates& states = sf::RenderStates::Default) const;
        bool empty() const { return shapes.getVertexCount() == 0; }

    private:
        sf::VertexArray shapes{sf::PrimitiveType::Triangles};
        void corner(sf::Vector2f point, sf::Color color);
    };

    // Points along a smooth curve that starts at a, bends towards b and ends at c
    std::vector<sf::Vector2f> curve(sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, int steps = 16);
    sf::Color mixed(sf::Color a, sf::Color b, float share);   // share of b, 0 to 1
    sf::Color faded(sf::Color color, float alpha);            // alpha 0 to 1
}

#endif
