#include "../include/Rickshaw.h"
#include "../include/Constants.h"
#include "../include/CustomExceptions.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>

using namespace KUET;
using namespace std;

namespace {
    constexpr float kPi = 3.14159265f;
    constexpr float kWheelRadius = 12.65f;
    constexpr float kAxleDistance = 50.f;

    // Campus limits for the rickshaw
    constexpr float kMinX = 80.f, kMaxX = 1920.f, kMinY = 80.f, kMaxY = 1440.f;

    float wrapAngle(float a) {
        while (a > kPi) a -= 2.f * kPi;
        while (a < -kPi) a += 2.f * kPi;
        return a;
    }
    // Share of the way to a target to cover in dt; the same at any frame rate
    float approach(float rate, float dt) { return 1.f - std::exp(-rate * dt); }
    float smoothStep(float from, float to, float v) {
        const float k = std::clamp((v - from) / (to - from), 0.f, 1.f);
        return k * k * (3.f - 2.f * k);
    }
    float randomBetween(float from, float to) { return from + (to - from) * (float)std::rand() / (float)RAND_MAX; }

    void appendDisc(sf::VertexArray& out, sf::Vector2f at, float radius, sf::Color middle, sf::Color edge) {
        constexpr int sides = 12;
        for (int i = 0; i < sides; ++i) {
            const float a = 2.f * kPi * i / sides, b = 2.f * kPi * (i + 1) / sides;
            out.append({at, middle});
            out.append({at + sf::Vector2f(std::cos(a), std::sin(a)) * radius, edge});
            out.append({at + sf::Vector2f(std::cos(b), std::sin(b)) * radius, edge});
        }
    }
    void appendLine(sf::VertexArray& out, sf::Vector2f a, sf::Vector2f b, float width, sf::Color ca, sf::Color cb) {
        const sf::Vector2f along = b - a;
        const float length = along.length();
        if (length < 0.01f) return;
        const sf::Vector2f side = sf::Vector2f(-along.y, along.x) * (width * 0.5f / length);
        out.append({a + side, ca}); out.append({a - side, ca}); out.append({b - side, cb});
        out.append({a + side, ca}); out.append({b - side, cb}); out.append({b + side, cb});
    }
}

void Rickshaw::Spring::follow(float target, float stiffness, float damping, float dt) {
    speed += ((target - value) * stiffness - speed * damping) * dt;
    value += speed * dt;
}

Rickshaw::Rickshaw(float sx, float sy)
    : Vehicle(sx, sy), hasTurbo(false), pedalling(false), boosting(false),
      shake(0.f), dustTimer(0.f) {
    placeAt(sx, sy);
    applyPaint(0);
}

void Rickshaw::placeAt(float nx, float ny) {
    x = nx;
    y = ny;
    heading = kPi;      // side on, as if waiting for a passenger
    stop();
    pitch = lean = lift = Spring{};
    shake = 0.f;
    puffs.clear();
    tracks.clear();
    pose.steer = pose.pitch = pose.roll = pose.lift = pose.effort = 0.f;
    pose.passenger = false;
    pose.hoodFold = 0.f;
}

void Rickshaw::stop() {
    rollSpeed = turnRate = 0.f;
    velocity = {0.f, 0.f};
    pedalling = boosting = false;
    detourTime = 0.f;
}

Rickshaw& Rickshaw::operator+(string upgrade) {
    if (upgrade == "Turbo") {
        hasTurbo = true;
        pose.body = sf::Color(255, 100, 50);
        pose.hood = sf::Color(200, 50, 50);
    }
    return *this;
}

void Rickshaw::resetVisuals() {
    applyPaint(0);
}

void Rickshaw::applyPaint(int index) {
    switch (index) {
        case 0: // Classic Yellow
            pose.body = sf::Color(255, 215, 0);
            pose.hood = sf::Color(100, 150, 200);
            pose.trim = sf::Color(200, 150, 50);
            break;
        case 1: // Crystal Blue
            pose.body = sf::Color(60, 160, 255);
            pose.hood = sf::Color(200, 230, 250);
            pose.trim = sf::Color(40, 90, 160);
            break;
        case 2: // Racing Red
            pose.body = sf::Color(235, 60, 60);
            pose.hood = sf::Color(255, 230, 190);
            pose.trim = sf::Color(150, 30, 30);
            break;
        case 3: // Royal Gold
            pose.body = sf::Color(233, 150, 104);
            pose.hood = sf::Color(255, 255, 200);
            pose.trim = sf::Color(190, 110, 60);
            break;
        default: // Night Shadow
            pose.body = sf::Color(70, 70, 90);
            pose.hood = sf::Color(150, 160, 190);
            pose.trim = sf::Color(45, 45, 60);
            break;
    }
}

void Rickshaw::setTimeOfDay(int timeMode) {
    pose.lamp = timeMode == TIME_NIGHT ? 1.f : timeMode == TIME_AFTERNOON ? 0.45f : 0.f;
}

// ── Driving ─────────────────────────────────────────────────────────────────

void Rickshaw::update(float dt) {
    using Key = sf::Keyboard::Key;
    auto held = [](Key a, Key b) { return sf::Keyboard::isKeyPressed(a) || sf::Keyboard::isKeyPressed(b); };
    sf::Vector2f direction;
    if (held(Key::W, Key::Up))    direction.y -= 1.f;
    if (held(Key::S, Key::Down))  direction.y += 1.f;
    if (held(Key::A, Key::Left))  direction.x -= 1.f;
    if (held(Key::D, Key::Right)) direction.x += 1.f;
    drive(dt, direction, sf::Keyboard::isKeyPressed(Key::LShift));
}

void Rickshaw::drive(float dt, sf::Vector2f direction, bool boost) {
    pedalling = direction.x != 0.f || direction.y != 0.f;
    // Boost only counts (and burns fuel) while actually driving
    boosting = pedalling && boost;
    if (boosting && boostCallback) boostCallback();
    if (pedalling) fuel = std::max(0.f, fuel - (boosting ? 3.5f : 2.0f) * dt);

    // Small steps keep the ride the same on fast and slow computers
    const int steps = std::max(1, (int)std::ceil(dt * 120.f));
    for (int i = 0; i < steps; ++i) step(dt / steps, direction);
}

bool Rickshaw::isOnRoad() const {
    constexpr float shoulder = 12.f;
    if (roads.empty()) return true;
    return std::any_of(roads.begin(), roads.end(), [&](const CampusRoad& r) {
        return x >= r.x - shoulder && x <= r.x + r.width + shoulder
            && y >= r.y - shoulder && y <= r.y + r.height + shoulder;
    });
}

float Rickshaw::topSpeed() const {
    return speed * speedMult * (hasTurbo ? 2.5f : 1.f) * (boosting ? 1.5f : 1.f) * (isOnRoad() ? 1.f : 0.65f);
}

float Rickshaw::getSpeedFraction() const {
    return std::min(1.f, getSpeed() / (speed * speedMult * (hasTurbo ? 2.5f : 1.f)));
}

// The angle to steer for: along the held keys, eased towards the middle of the
// road when driving along one. Diagonals are never corrected, so the driver can
// always leave the road or go around a pothole.
float Rickshaw::steerToLane(sf::Vector2f direction) const {
    if (detourTime > 0.f && direction.dot(detour) >= 0.f) {
        const sf::Vector2f around = direction.normalized() * 0.3f + detour;
        return std::atan2(around.y, around.x);
    }
    const float wanted = std::atan2(direction.y, direction.x);
    if (direction.x != 0.f && direction.y != 0.f) return wanted;

    constexpr float reach = 75.f, ends = 40.f;
    const bool vertical = direction.x == 0.f;
    float offset = 0.f, nearest = reach;
    for (const auto& r : roads) {
        if (r.isVertical != vertical) continue;
        const float along = vertical ? y - r.y : x - r.x;
        if (along < -ends || along > (vertical ? r.height : r.width) + ends) continue;
        const float across = vertical ? r.x + r.width * 0.5f - x : r.y + r.height * 0.5f - y;
        if (std::fabs(across) < nearest) {
            nearest = std::fabs(across);
            offset = across;
        }
    }
    const float correction = std::clamp(std::atan(offset * 2.6f / std::max(rollSpeed, 120.f)), -0.40f, 0.40f);
    // The middle of the road is clockwise of the way we go, or counter-clockwise
    const float side = vertical ? -direction.y : direction.x;
    return wanted + correction * side;
}

void Rickshaw::step(float dt, sf::Vector2f direction) {
    const float before = rollSpeed;
    if (pedalling) {
        const float error = wrapAngle(steerToLane(direction) - heading);
        // Brake for a corner, then pick up speed on the way out
        const float target = topSpeed() * (1.f - 0.65f * smoothStep(0.45f, 1.7f, std::fabs(error)));
        rollSpeed += (target - rollSpeed) * approach(target > rollSpeed ? 2.8f : 8.f, dt);
        // The faster it goes, the wider the turn
        const float sharpest = std::clamp(rollSpeed / (16.f + 0.13f * rollSpeed), 3.6f, 5.5f);
        turnRate += (std::clamp(error * 6.f, -sharpest, sharpest) - turnRate) * approach(18.f, dt);
    } else {
        rollSpeed = std::max(0.f, rollSpeed - (1.8f * rollSpeed + 60.f) * dt);
        turnRate -= turnRate * approach(10.f, dt);
    }
    heading = wrapAngle(heading + turnRate * dt);
    detourTime -= dt;

    // The wheels grip less on soft ground and at turbo speed, so it slides a little
    const sf::Vector2f forward(std::cos(heading), std::sin(heading));
    const float grip = isOnRoad() && rollSpeed < 330.f ? 14.f : 7.f;
    velocity += (forward * rollSpeed - velocity) * approach(grip, dt);
    if (rollSpeed <= 0.f && velocity.length() < 2.f) velocity = {0.f, 0.f};

    x += velocity.x * dt;
    y += velocity.y * dt;
    if (x < kMinX || x > kMaxX) velocity.x = 0.f;
    if (y < kMinY || y > kMaxY) velocity.y = 0.f;
    if (x < kMinX || x > kMaxX || y < kMinY || y > kMaxY) rollSpeed = std::max(0.f, velocity.dot(forward));
    x = std::clamp(x, kMinX, kMaxX);
    y = std::clamp(y, kMinY, kMaxY);

    animate(dt, (rollSpeed - before) / dt);
}

sf::FloatRect Rickshaw::getBounds() const {
    constexpr float halfLength = 36.f, halfWidth = 16.f, ahead = 6.f;
    const float c = std::cos(heading), s = std::sin(heading);
    const sf::Vector2f half(std::fabs(c) * halfLength + std::fabs(s) * halfWidth,
                            std::fabs(s) * halfLength + std::fabs(c) * halfWidth);
    return sf::FloatRect(sf::Vector2f(x + c * ahead, y + s * ahead) - half, half * 2.f);
}

bool Rickshaw::pushOutOf(const sf::FloatRect& solid) {
    const sf::FloatRect me = getBounds();
    if (!me.findIntersection(solid)) return false;

    const float left   = me.position.x + me.size.x - solid.position.x;
    const float right  = solid.position.x + solid.size.x - me.position.x;
    const float top    = me.position.y + me.size.y - solid.position.y;
    const float bottom = solid.position.y + solid.size.y - me.position.y;
    float impact = 0.f;
    if (std::min(left, right) < std::min(top, bottom)) {
        const float push = left < right ? -left : right;
        x += push;
        if (velocity.x * push < 0.f) {
            impact = std::fabs(velocity.x);
            velocity.x = 0.f;
            lookForDetour({0.f, 1.f}, top, bottom);
        }
    } else {
        const float push = top < bottom ? -top : bottom;
        y += push;
        if (velocity.y * push < 0.f) {
            impact = std::fabs(velocity.y);
            velocity.y = 0.f;
            lookForDetour({1.f, 0.f}, left, right);
        }
    }
    // Only the speed along the wall is left
    rollSpeed = std::max(0.f, velocity.dot({std::cos(heading), std::sin(heading)}));
    if (impact > 90.f) {
        shake = std::max(shake, std::min(1.f, impact / 300.f));
        pitch.speed -= std::min(1.2f, impact / 200.f);
    }
    return true;
}

// Caught on the corner of a building: if the way past it is short, steer around it.
// `backward` and `forward` are the distances to get clear of the wall.
void Rickshaw::lookForDetour(sf::Vector2f along, float backward, float forward) {
    constexpr float shortWay = 60.f;
    if (std::min(backward, forward) > shortWay) return;
    detour = backward < forward ? along * -1.f : along;
    detourTime = 0.25f;
}

void Rickshaw::hitBump() {
    rollSpeed *= 0.6f;
    velocity *= 0.6f;
    lift.speed += 75.f;
    pitch.speed += 1.4f;
    shake = 1.f;
}

// ── Looks ───────────────────────────────────────────────────────────────────

void Rickshaw::animate(float dt, float acceleration) {
    const float pace = rollSpeed / 200.f;
    const bool onRoad = isOnRoad();

    pose.wheelTurn = wrapAngle(pose.wheelTurn - rollSpeed * dt / kWheelRadius);
    if (pedalling) pose.pedalTurn = wrapAngle(pose.pedalTurn + (3.f + 8.f * std::min(pace, 1.4f)) * dt);   // else it freewheels
    const float steer = std::atan(kAxleDistance * turnRate / std::max(rollSpeed, 60.f));
    pose.steer += (std::clamp(steer, -0.75f, 0.75f) - pose.steer) * approach(14.f, dt);

    // The body leans back when it speeds up, forward when it brakes and out of a turn
    pitch.follow(std::clamp(acceleration * 0.00012f, -0.09f, 0.09f), 180.f, 15.f, dt);
    lean.follow(std::clamp(-rollSpeed * turnRate * 0.00011f, -0.11f, 0.11f), 160.f, 14.f, dt);
    lift.follow(0.f, 260.f, 13.f, dt);
    const float rough = (onRoad ? 0.35f : 1.3f) * std::min(1.f, pace * 1.5f);
    pose.pitch = pitch.value;
    pose.roll = lean.value + rough * 0.012f * std::sin(pose.wheelTurn * 3.f);
    pose.lift = std::max(-3.f, lift.value) + rough * std::sin(pose.wheelTurn * 2.f + 1.f);

    const float effort = !pedalling ? 0.f : boosting || hasTurbo ? 1.f : acceleration > 150.f ? 0.7f : 0.15f;
    pose.effort += (effort - pose.effort) * approach(6.f, dt);
    pose.hoodFold += ((pose.passenger ? 1.f : 0.f) - pose.hoodFold) * approach(5.f, dt);
    shake = std::max(0.f, shake - 2.6f * dt);

    addDust(dt, acceleration);
}

void Rickshaw::addDust(float dt, float acceleration) {
    for (auto& p : puffs) {
        p.age += dt;
        p.at += p.drift * dt;
        if (!p.streak) p.size += 14.f * dt;
    }
    puffs.erase(std::remove_if(puffs.begin(), puffs.end(), [](const Puff& p) { return p.age >= p.life; }), puffs.end());
    for (auto& t : tracks) t.age += dt;
    while (!tracks.empty() && tracks.front().age > 4.f) tracks.pop_front();

    const sf::Vector2f forward(std::cos(heading), std::sin(heading)), right(-forward.y, forward.x);
    const sf::Vector2f axle = sf::Vector2f(x, y) - forward * 19.5f;
    const bool onRoad = isOnRoad();
    const bool skidding = rollSpeed > 90.f && (acceleration < -450.f || (velocity - forward * rollSpeed).length() > 75.f);
    for (int i = 0; i < 2; ++i) {
        const sf::Vector2f wheel = axle + right * (i ? 17.f : -17.f);
        const float moved = (wheel - lastRear[i]).length();
        if (moved > 30.f) lastRear[i] = wheel;                   // just placed here
        else if (moved > 5.f) {
            if (!onRoad || skidding) tracks.push_back({lastRear[i], wheel, 0.f});
            lastRear[i] = wheel;
        }
    }

    float perSecond = 0.f;
    if (rollSpeed > 40.f) perSecond = !onRoad ? 26.f : skidding || boosting ? 20.f : acceleration > 250.f ? 10.f : 0.f;
    dustTimer += perSecond * dt;
    while (dustTimer >= 1.f) {
        dustTimer -= 1.f;
        const sf::Vector2f wheel = axle + right * (std::rand() % 2 ? 17.f : -17.f);
        puffs.push_back({wheel - forward * 8.f + sf::Vector2f(randomBetween(-3.f, 3.f), randomBetween(-3.f, 3.f)),
                         velocity * 0.18f + sf::Vector2f(randomBetween(-12.f, 12.f), randomBetween(-22.f, -4.f)),
                         0.f, randomBetween(0.45f, 0.85f), randomBetween(3.f, 5.5f), false});
        if (boosting && rollSpeed > 180.f)
            puffs.push_back({sf::Vector2f(x, y) + right * randomBetween(-34.f, 34.f) + forward * randomBetween(-50.f, 20.f) - sf::Vector2f(0.f, 18.f),
                             velocity * 0.25f, 0.f, 0.28f, randomBetween(26.f, 52.f), true});
    }
}

sf::Vector2f Rickshaw::getShake() const {
    const float k = shake * shake * 7.f, t = shake * 40.f;
    return {std::sin(t * 1.3f) * k, std::cos(t) * k};
}

void Rickshaw::draw(sf::RenderWindow& window) {
    sf::VertexArray ground(sf::PrimitiveType::Triangles), air(sf::PrimitiveType::Triangles);
    for (const auto& t : tracks) {
        const sf::Color mark(45, 38, 28, (std::uint8_t)(70.f * (1.f - t.age / 4.f)));
        appendLine(ground, t.from, t.to, 3.f, mark, mark);
    }
    for (const auto& p : puffs) {
        const float left = 1.f - p.age / p.life;
        if (p.streak) {
            const float speedNow = std::max(1.f, velocity.length());
            appendLine(air, p.at, p.at - velocity * (p.size / speedNow), 1.8f,
                       sf::Color(255, 255, 255, (std::uint8_t)(150.f * left)), sf::Color(255, 255, 255, 0));
        } else {
            appendDisc(ground, p.at, p.size, sf::Color(224, 208, 172, (std::uint8_t)(150.f * left)), sf::Color(224, 208, 172, 0));
        }
    }
    window.draw(ground);

    pose.position = {x, y};
    pose.heading = heading;
    drawRickshaw(window, pose);
    window.draw(air);
}

// ── Damage and fares ────────────────────────────────────────────────────────

void Rickshaw::takeDamage(int amount) {
    // Garage armor scales incoming damage (armorMult: 1.0 = none, 0.4 = level 3).
    // A hit always costs at least 1 point so it still counts for No Damage rides.
    int real = amount;
    if (amount > 0) {
        real = (int)std::lround(amount * armorMult);
        if (real < 1) real = 1;
    }
    health -= real;
    if (health < 0) health = 0;

    if (damageCallback) damageCallback(real);
}

void Rickshaw::setDamageCallback(std::function<void(int)> callback) {
    damageCallback = callback;
}

void Rickshaw::setBoostCallback(std::function<void()> callback) {
    boostCallback = callback;
}

int Rickshaw::CalculateFare() {
    return 30;
}
