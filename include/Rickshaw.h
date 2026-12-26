#ifndef RICKSHAW_H
#define RICKSHAW_H

#include "Vehicle.h"
#include "Campus.h"
#include "RickshawModel.h"
#include <array>
#include <deque>
#include <string>
#include <vector>
#include <functional>

namespace KUET {
    class Rickshaw : public Vehicle {
        friend class Mechanic; //mechanic friend to access all vehicles
    private:
        // Value that follows a target like a body on springs
        struct Spring {
            float value = 0.f, speed = 0.f;
            void follow(float target, float stiffness, float damping, float dt);
        };
        struct Puff {               // dust behind the wheels, or a streak while boosting
            sf::Vector2f at, drift;
            float age, life, size;
            bool streak;
        };
        struct Track {              // wheel mark on soft ground
            sf::Vector2f from, to;
            float age;
        };

        bool hasTurbo;
        std::vector<CampusRoad> roads;

        // Motion: the rickshaw rolls the way it points, and turns by steering
        float heading;              // radians, 0 = right, clockwise on screen
        float rollSpeed;            // units per second along the heading
        float turnRate;             // radians per second
        sf::Vector2f velocity;      // what it really does on the ground (slides a little)
        bool pedalling;
        bool boosting;
        sf::Vector2f detour;        // the way around a corner it is stuck on
        float detourTime;
        float tyreGrip;
        bool hoodUp;

        // Animation
        RickshawPose pose;
        Spring pitch, lean, lift;
        float shake;
        float dustTimer;
        std::vector<Puff> puffs;
        std::deque<Track> tracks;
        sf::Vector2f lastRear[2];

        std::function<void(int)> damageCallback;
        std::function<void()> boostCallback;

        void step(float dt, sf::Vector2f direction);
        void animate(float dt, float acceleration);
        void addDust(float dt, float acceleration);
        float steerToLane(sf::Vector2f direction) const;
        void lookForDetour(sf::Vector2f along, float backward, float forward);
        float topSpeed() const;

    public:
        Rickshaw(float sx, float sy);
        ~Rickshaw() = default;

        void update(float dt) override;     // reads the drive keys
        void draw(sf::RenderWindow& window) override;
        void takeDamage(int amount) override;
        int CalculateFare() override;
        Rickshaw& operator+(std::string upgrade);

        // One frame of driving: direction is the held keys, e.g. (1, 0) = right
        void drive(float dt, sf::Vector2f direction, bool boost);

        void setDamageCallback(std::function<void(int)> callback);
        void setBoostCallback(std::function<void()> callback);

        // Roads are faster than open ground, and the driver keeps to the lane
        void setRoads(std::vector<CampusRoad> campusRoads) { roads = std::move(campusRoads); }
        bool isOnRoad() const;

        // Upgrade support
        void setTurbo(bool on) { hasTurbo = on; }
        bool getHasTurbo() const { return hasTurbo; }
        void applyPaint(int index);
        void resetVisuals();

        float getX() const { return x; }
        float getY() const { return y; }
        float getHeading() const { return heading; }
        float getSpeed() const { return velocity.length(); }
        float getSpeedFraction() const;     // 0 = standing, 1 = normal top speed
        bool isBoosting() const { return boosting; }
        sf::Vector2f getVelocity() const { return velocity; }

        // Parks it somewhere, standing still; side on, as if waiting for a passenger
        void placeAt(float nx, float ny, float towards = 3.14159265f);
        void stop();
        bool pushOutOf(const sf::FloatRect& solid);
        void hitBump();                     // pothole or speed breaker under the wheels
        void nudge(sf::Vector2f by);        // pushed aside by another rickshaw
        // 1 on a dry road; less when it is wet, which means longer skids and braking
        void setGrip(float share) { tyreGrip = share; }

        void setPassengerAboard(bool aboard) { pose.passenger = aboard; }
        void keepHoodUp(bool up) { hoodUp = up; }     // over the passenger, in the rain
        void setTimeOfDay(int timeMode);
        sf::Vector2f getShake() const;      // camera shake after a hit

        // Ground covered by the wheels
        sf::FloatRect getBounds() const;
        // Where the front wheel and the two rear wheels touch it
        std::array<sf::Vector2f, 3> getWheels() const;
    };


    //  Template Usage for: Generic Vehicle Repair System

    class Mechanic {
    public:
        template <typename VehicleType>
        static void repair(VehicleType& v) {
            v.template updateStat<int>(v.health, 100);    // Health refill
            v.refillFuel();                               // Fuel refill to max capacity
        }
    };
}

#endif
