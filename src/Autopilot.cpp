#include "../include/Autopilot.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>

namespace KUET {

    namespace {
        constexpr float Cell = 20.f;
        constexpr int Columns = 100, Rows = 75;         // the campus is 2000 x 1500
        constexpr float Blocked = 0.f, Ground = 1.6f, Detour = 14.f;
        constexpr float Far = std::numeric_limits<float>::max();
        // Half a rickshaw, and a little room where it doesn't follow a road
        constexpr float RoadClearance = 17.f, Clearance = 26.f;

        sf::FloatRect grown(const sf::FloatRect& area, float by) {
            return {area.position - sf::Vector2f(by, by), area.size + sf::Vector2f(2.f * by, 2.f * by)};
        }
    }

    const CampusPaths& CampusPaths::get() {
        static const CampusPaths paths;
        return paths;
    }

    int CampusPaths::cellAt(sf::Vector2f place) {
        const int column = std::clamp((int)(place.x / Cell), 0, Columns - 1);
        const int row = std::clamp((int)(place.y / Cell), 0, Rows - 1);
        return row * Columns + column;
    }

    sf::Vector2f CampusPaths::middleOf(int cell) {
        return {(cell % Columns + 0.5f) * Cell, (cell / Columns + 0.5f) * Cell};
    }

    CampusPaths::CampusPaths() : price(Columns * Rows, Ground) {
        for (const auto& road : buildCampusRoads())
            for (int cell = 0; cell < (int)price.size(); ++cell) {
                const sf::Vector2f at = middleOf(cell);
                if (!sf::FloatRect({road.x, road.y}, {road.width, road.height}).contains(at)) continue;
                // The middle of the road is the best place to be
                const float off = road.isVertical ? std::fabs(at.x - road.x - road.width / 2.f) / road.width
                                                  : std::fabs(at.y - road.y - road.height / 2.f) / road.height;
                price[cell] = std::min(price[cell], 1.f + 0.5f * off);
            }
        const auto walls = buildCampusWalls();
        for (int cell = 0; cell < (int)price.size(); ++cell) {
            const sf::Vector2f at = middleOf(cell);
            const float room = price[cell] < Ground ? RoadClearance : Clearance;
            const bool outside = at.x < 80.f || at.x > 1920.f || at.y < 80.f || at.y > 1440.f + Cell / 2.f;
            if (outside || std::any_of(walls.begin(), walls.end(), [&](const sf::FloatRect& w) { return grown(w, room).contains(at); }))
                price[cell] = Blocked;
        }
    }

    int CampusPaths::openCellNear(sf::Vector2f place) const {
        const int wanted = cellAt(place);
        if (price[wanted] != Blocked) return wanted;
        int best = wanted;
        float nearest = Far;
        for (int cell = 0; cell < (int)price.size(); ++cell) {
            const float away = (middleOf(cell) - place).lengthSquared();
            if (price[cell] != Blocked && away < nearest) {
                nearest = away;
                best = cell;
            }
        }
        return best;
    }

    // Dijkstra's algorithm, starting from the point
    CampusPaths::Field CampusPaths::from(sf::Vector2f point, const std::vector<sf::FloatRect>& around) const {
        std::vector<float> toll(price);
        for (const auto& area : around) {
            const sf::FloatRect kept = grown(area, 18.f);
            for (int cell = 0; cell < (int)toll.size(); ++cell)
                if (toll[cell] != Blocked && kept.contains(middleOf(cell))) toll[cell] = Detour;
        }

        Field field;
        field.cost.assign(price.size(), Far);
        field.back.assign(price.size(), -1);
        using Entry = std::pair<float, int>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
        const int start = openCellNear(point);
        field.cost[start] = 0.f;
        open.push({0.f, start});
        while (!open.empty()) {
            const auto [cost, cell] = open.top();
            open.pop();
            if (cost > field.cost[cell]) continue;
            const int column = cell % Columns, row = cell / Columns;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    const int x = column + dx, y = row + dy;
                    if ((!dx && !dy) || x < 0 || x >= Columns || y < 0 || y >= Rows) continue;
                    const int other = y * Columns + x;
                    if (toll[other] == Blocked) continue;
                    // Not diagonally past the corner of a wall
                    if (dx && dy && (toll[row * Columns + x] == Blocked || toll[y * Columns + column] == Blocked)) continue;
                    const float total = cost + Cell * (dx && dy ? 1.4142f : 1.f) * (toll[cell] + toll[other]) / 2.f;
                    if (total < field.cost[other]) {
                        field.cost[other] = total;
                        field.back[other] = cell;
                        open.push({total, other});
                    }
                }
        }
        return field;
    }

    float CampusPaths::Field::at(sf::Vector2f place) const {
        return cost[CampusPaths::get().openCellNear(place)];
    }

    std::vector<sf::Vector2f> CampusPaths::way(sf::Vector2f start, sf::Vector2f end,
                                               const std::vector<sf::FloatRect>& around) const {
        const Field field = from(end, around);
        std::vector<sf::Vector2f> points;
        for (int cell = openCellNear(start); cell >= 0; cell = field.back[cell]) points.push_back(middleOf(cell));
        points.push_back(end);
        return points;
    }

    sf::Vector2f Autopilot::steer(sf::Vector2f position) {
        // Looks a little ahead, which rounds the corners
        constexpr float ahead = 58.f, atTheEnd = 24.f;
        while (next < way.size() && (way[next] - position).length() < (next + 1 == way.size() ? atTheEnd : ahead)) ++next;
        if (arrived()) return {0.f, 0.f};
        return (way[next] - position).normalized();
    }

}
