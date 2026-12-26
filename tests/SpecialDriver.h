#ifndef SPECIAL_DRIVER_H
#define SPECIAL_DRIVER_H

#include "../include/SpecialMissions.h"
#include <algorithm>
#include <cmath>

// Plays a special ride the way a player would: along the roads, around the
// potholes, slowly over speed breakers, and stopping where it has to. The
// reckless one takes the shortest way at full speed and only stops at the end.
class SpecialDriver {
public:
    using Point = sf::Vector2f;
    bool careful = true;

    static bool shouldPickUp(KUET::SpecialMission& ride, const KUET::Rickshaw& rickshaw) {
        const Point person(ride.person().getX(), ride.person().getY());
        return !ride.isPassengerPicked() && (person - place(rickshaw)).length() < 70.f;
    }

    // Which way to hold the keys in this frame
    Point steer(KUET::SpecialMission& ride, const KUET::Rickshaw& rickshaw, const std::vector<KUET::CampusHazard>& hazards) {
        using Kind = KUET::CampusHazard::Kind;
        const Point at = place(rickshaw);
        const Point wanted = ride.isPassengerPicked() ? Point(ride.getTargetX(), ride.getTargetY())
                                                      : Point(ride.person().getX(), ride.person().getY());
        if (wanted != goal) {
            goal = wanted;
            std::vector<sf::FloatRect> around;
            if (careful)
                for (const auto& h : hazards)
                    if (h.kind == Kind::Pothole) around.push_back(h.area());
            pilot.follow(KUET::CampusPaths::get().way(at, goal, around));
        }
        const float away = (goal - at).length(), speed = rickshaw.getSpeed();
        Point direction = pilot.steer(at);
        if (!careful) return direction;

        // Past a pothole on the side where the road has more room
        const Point along = std::fabs(direction.x) > std::fabs(direction.y) ? Point(direction.x > 0.f ? 1.f : -1.f, 0.f)
                                                                            : Point(0.f, direction.y > 0.f ? 1.f : -1.f);
        const Point side = along.perpendicular();
        const float room = along.x != 0.f ? 30.f : 35.f;
        float nearest = 270.f;
        for (const auto& h : hazards) {
            const Point to = h.at - at;
            const float ahead = to.dot(along);
            if (h.kind != Kind::Pothole || ahead < -45.f || ahead > nearest || std::fabs(to.dot(side)) > 50.f) continue;
            const Point left = h.at - side * room, right = h.at + side * room;
            nearest = ahead;
            const float drift = ((offRoad(left) < offRoad(right) ? left : right) - at).dot(side);
            direction = (along + side * std::clamp(drift / 25.f, -1.f, 1.f)).normalized();
        }
        if (speed > (nearest < 120.f ? 100.f : nearest < 270.f ? 150.f : 1000.f)) direction = {};
        for (const auto& h : hazards)
            if (h.kind == Kind::Breaker && (h.at - at).length() < 55.f + speed * 0.45f && speed > 70.f) direction = {};
        if (away < 40.f + speed * 0.42f * (ride.rain() > 0.f ? 1.9f : 1.f) && speed > 25.f) direction = {};
        if (away < 45.f) direction = {};
        return direction;
    }

private:
    KUET::Autopilot pilot;
    Point goal;

    static Point place(const KUET::Rickshaw& rickshaw) { return {rickshaw.getX(), rickshaw.getY()}; }
    static float offRoad(Point at) {
        static const auto roads = KUET::buildCampusRoads();
        float off = 1e9f;
        for (const auto& r : roads) {
            const float along = r.isVertical ? at.y - r.y : at.x - r.x, length = r.isVertical ? r.height : r.width;
            if (along >= 0.f && along <= length)
                off = std::min(off, r.isVertical ? std::fabs(at.x - r.x - r.width / 2.f) : std::fabs(at.y - r.y - r.height / 2.f));
        }
        return off + (at.y > 1440.f ? 500.f : 0.f);       // the campus ends there
    }
};

#endif
