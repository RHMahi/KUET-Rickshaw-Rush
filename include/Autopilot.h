#ifndef AUTOPILOT_H
#define AUTOPILOT_H

#include "Campus.h"
#include "Rickshaw.h"
#include <vector>

namespace KUET {

    // Finds the way over the campus: along the roads where it can, over open
    // ground where that is much shorter, and never through a building or a pond.
    class CampusPaths {
    public:
        static const CampusPaths& get();

        // How far every place is from one point, driven. Off-road counts as longer.
        class Field {
        public:
            float at(sf::Vector2f place) const;
        private:
            friend class CampusPaths;
            std::vector<float> cost;
            std::vector<int> back;      // the next cell on the way to the point
        };
        // Areas in `around` are only crossed when there is no other way
        Field from(sf::Vector2f point, const std::vector<sf::FloatRect>& around = {}) const;
        std::vector<sf::Vector2f> way(sf::Vector2f start, sf::Vector2f end,
                                      const std::vector<sf::FloatRect>& around = {}) const;

    private:
        CampusPaths();
        std::vector<float> price;       // of crossing a cell; 0 = blocked
        static int cellAt(sf::Vector2f place);
        static sf::Vector2f middleOf(int cell);
        int openCellNear(sf::Vector2f place) const;
    };

    // Steers a rickshaw along a way, like a player holding the drive keys
    class Autopilot {
    public:
        void follow(std::vector<sf::Vector2f> points) { way = std::move(points); next = 0; }
        void stop() { way.clear(); next = 0; }
        // The direction to drive in now; (0, 0) at the end
        sf::Vector2f steer(sf::Vector2f position);
        bool arrived() const { return next >= way.size(); }
    private:
        std::vector<sf::Vector2f> way;
        std::size_t next = 0;
    };

}

#endif
