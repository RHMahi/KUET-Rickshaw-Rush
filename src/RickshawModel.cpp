#include "../include/RickshawModel.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace KUET {
namespace {

constexpr float kPi    = 3.14159265f;
constexpr float kScale = 1.15f;   // model units to map units
constexpr float kTilt  = 0.80f;   // how far up the screen one unit of height goes

struct Vec3 {
    float x, y, z;
};
Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 operator*(Vec3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
Vec3 unit(Vec3 a) {
    const float length = std::sqrt(dot(a, a));
    return length > 1e-5f ? a * (1.f / length) : Vec3{0.f, 0.f, 1.f};
}

// The map is seen from above and slightly from the south; the sun is up and to the left
const Vec3 kToViewer = unit({0.f, kTilt, 1.f});
const Vec3 kToSun    = unit({-0.5f, -0.2f, 0.84f});

sf::Color shade(sf::Color c, float k) {
    auto channel = [k](std::uint8_t v) { return (std::uint8_t)std::clamp(v * k, 0.f, 255.f); };
    return sf::Color(channel(c.r), channel(c.g), channel(c.b), c.a);
}
sf::Color blend(sf::Color a, sf::Color b, float k) {
    auto channel = [k](std::uint8_t u, std::uint8_t v) { return (std::uint8_t)(u + (v - u) * k); };
    return sf::Color(channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b), a.a);
}

const sf::Color kTyre(34, 34, 38), kSteel(190, 195, 205), kFrame(52, 56, 70), kSeat(176, 34, 48);
const sf::Color kGold(250, 205, 70), kWood(120, 82, 48);

// Collects flat pieces, then paints them from the farthest to the nearest.
// Model space: x = forward, y = to the driver's right, z = up, origin on the ground.
class Sculptor {
public:
    explicit Sculptor(const RickshawPose& p)
        : pose(p), cosH(std::cos(p.heading)), sinH(std::sin(p.heading)),
          cosS(std::cos(p.steer)), sinS(std::sin(p.steer)) {
        pieces.reserve(420);
    }

    // Parts that turn with the handlebar
    Vec3 steered(Vec3 p) const {
        constexpr float axis = 21.f;
        const float f = p.x - axis;
        return {axis + f * cosS - p.y * sinS, f * sinS + p.y * cosS, p.z};
    }

    // Wheels stay on the ground; everything else moves on the springs
    bool sprung = true;

    void face(std::initializer_list<Vec3> corners, sf::Color color, float bias = 0.f) {
        std::array<Vec3, 4> w{};
        std::size_t n = 0;
        Vec3 middle{0.f, 0.f, 0.f};
        for (Vec3 c : corners) {
            w[n] = world(c);
            middle = middle + w[n++];
        }
        middle = middle * (1.f / (float)n);
        Vec3 normal = unit(cross(w[1] - w[0], w[2] - w[0]));
        if (dot(normal, kToViewer) < 0.f) normal = normal * -1.f;

        Piece piece;
        piece.count = (int)n;
        for (std::size_t i = 0; i < n; ++i) piece.at[i] = screen(w[i]);
        piece.depth = dot(middle, kToViewer) + bias;
        piece.color = shade(color, 0.80f + 0.25f * dot(normal, kToSun));
        pieces.push_back(piece);
    }

    // A face that is only painted on the side that `outside` points to
    void outerFace(std::initializer_list<Vec3> corners, Vec3 outside, sf::Color color, float bias = 0.f) {
        if (dot(direction(outside), kToViewer) > 0.02f) face(corners, color, bias);
    }

    void box(Vec3 lo, Vec3 hi, sf::Color color) {
        const float x0 = lo.x, y0 = lo.y, z0 = lo.z, x1 = hi.x, y1 = hi.y, z1 = hi.z;
        outerFace({{x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}}, {0, 0, 1}, color);
        outerFace({{x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {x1, y0, z1}}, {1, 0, 0}, color);
        outerFace({{x0, y0, z0}, {x0, y1, z0}, {x0, y1, z1}, {x0, y0, z1}}, {-1, 0, 0}, color);
        outerFace({{x0, y1, z0}, {x1, y1, z0}, {x1, y1, z1}, {x0, y1, z1}}, {0, 1, 0}, color);
        outerFace({{x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}}, {0, -1, 0}, color);
    }

    // A round bar (or an arm, a leg, a head when both ends are the same point)
    void bar(Vec3 a, Vec3 b, float radiusA, float radiusB, sf::Color color, float bias = 0.f) {
        const Vec3 wa = world(a), wb = world(b);
        Piece piece;
        piece.count = 0;
        piece.at[0] = screen(wa);
        piece.at[1] = screen(wb);
        piece.radius[0] = radiusA * kScale;
        piece.radius[1] = radiusB * kScale;
        piece.depth = dot((wa + wb) * 0.5f, kToViewer) + bias;
        piece.color = color;
        pieces.push_back(piece);
    }
    void bar(Vec3 a, Vec3 b, float radius, sf::Color color, float bias = 0.f) { bar(a, b, radius, radius, color, bias); }
    void ball(Vec3 c, float radius, sf::Color color, float bias = 0.f) { bar(c, c, radius, radius, color, bias); }

    void shadow(sf::VertexArray& out) const;
    void paint(sf::VertexArray& out);

    Vec3 world(Vec3 p) const {
        p = p * kScale;
        if (sprung) {
            const float height = p.z;
            p.z += pose.lift + p.x * pose.pitch - p.y * pose.roll;
            p.x -= height * pose.pitch;
            p.y += height * pose.roll;
        }
        return {p.x * cosH - p.y * sinH, p.x * sinH + p.y * cosH, p.z};
    }
    sf::Vector2f screen(Vec3 w) const {
        return {pose.position.x + w.x, pose.position.y + w.y - w.z * kTilt};
    }
    Vec3 direction(Vec3 d) const { return {d.x * cosH - d.y * sinH, d.x * sinH + d.y * cosH, d.z}; }

private:
    struct Piece {
        std::array<sf::Vector2f, 4> at;
        std::array<float, 2> radius{};
        int count = 0;      // corners, or 0 for a round bar
        float depth = 0.f;
        sf::Color color;
    };

    const RickshawPose& pose;
    float cosH, sinH, cosS, sinS;
    std::vector<Piece> pieces;
};

void triangle(sf::VertexArray& out, sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, sf::Color color) {
    out.append({a, color});
    out.append({b, color});
    out.append({c, color});
}

void Sculptor::paint(sf::VertexArray& out) {
    std::stable_sort(pieces.begin(), pieces.end(),
                     [](const Piece& a, const Piece& b) { return a.depth < b.depth; });
    for (const Piece& p : pieces) {
        if (p.count > 0) {
            for (int i = 2; i < p.count; ++i) triangle(out, p.at[0], p.at[i - 1], p.at[i], p.color);
            continue;
        }
        // Round bar: a disc at each end and a quad between them
        constexpr int kSides = 14;
        const int ends = p.at[0] == p.at[1] ? 1 : 2;
        for (int e = 0; e < ends; ++e) {
            if (p.radius[e] < 0.9f) continue;   // too thin for a round end to show
            for (int i = 0; i < kSides; ++i) {
                const float a = 2.f * kPi * i / kSides, b = 2.f * kPi * (i + 1) / kSides;
                triangle(out, p.at[e], p.at[e] + sf::Vector2f(std::cos(a), std::sin(a)) * p.radius[e],
                         p.at[e] + sf::Vector2f(std::cos(b), std::sin(b)) * p.radius[e], p.color);
            }
        }
        if (ends == 2) {
            const sf::Vector2f along = p.at[1] - p.at[0];
            const float length = along.length();
            if (length < 0.01f) continue;
            const sf::Vector2f side(-along.y / length, along.x / length);
            const sf::Vector2f a0 = p.at[0] + side * p.radius[0], a1 = p.at[0] - side * p.radius[0];
            const sf::Vector2f b0 = p.at[1] + side * p.radius[1], b1 = p.at[1] - side * p.radius[1];
            triangle(out, a0, a1, b1, p.color);
            triangle(out, a0, b1, b0, p.color);
        }
    }
}

// One shadow shape: the outline of the hood, body and wheels laid down on the road
void Sculptor::shadow(sf::VertexArray& out) const {
    static const Vec3 corners[] = {
        {-28, -14, 22}, {-28, 14, 22}, {-14, -14, 53}, {-14, 14, 53}, {-4, -14, 45}, {-4, 14, 45},
        {-27, -16, 0}, {-27, 16, 0}, {-8, -16, 0}, {-8, 16, 0}, {36, -2, 0}, {36, 2, 0}, {14, 0, 52},
    };
    std::vector<sf::Vector2f> points;
    for (Vec3 c : corners) {
        const Vec3 w = world(c);
        points.push_back({pose.position.x + w.x + w.z * 0.38f, pose.position.y + w.y + w.z * 0.06f});
    }
    // Convex hull (gift wrapping; there are only a few points)
    std::size_t start = 0;
    for (std::size_t i = 1; i < points.size(); ++i)
        if (points[i].x < points[start].x) start = i;
    std::vector<sf::Vector2f> hull;
    std::size_t current = start;
    do {
        hull.push_back(points[current]);
        std::size_t next = (current + 1) % points.size();
        for (std::size_t i = 0; i < points.size(); ++i)
            if ((points[next] - points[current]).cross(points[i] - points[current]) < 0.f) next = i;
        current = next;
    } while (current != start && hull.size() < points.size());

    // A soft edge: solid in the middle, fading out over the last few units
    sf::Vector2f middle;
    for (const auto& p : hull) middle += p / (float)hull.size();
    const sf::Color dark(0, 0, 0, 78), clear(0, 0, 0, 0);
    for (std::size_t i = 0; i < hull.size(); ++i) {
        const sf::Vector2f a = hull[i], b = hull[(i + 1) % hull.size()];
        const sf::Vector2f a1 = middle + (a - middle) * 0.92f, b1 = middle + (b - middle) * 0.92f;
        const sf::Vector2f a2 = middle + (a - middle) * 1.10f, b2 = middle + (b - middle) * 1.10f;
        triangle(out, middle, a1, b1, dark);
        out.append({a1, dark}); out.append({a2, clear}); out.append({b2, clear});
        out.append({a1, dark}); out.append({b2, clear}); out.append({b1, dark});
    }
}

// The point where a two-part limb bends (elbow or knee)
Vec3 bend(Vec3 from, Vec3 to, float partLength, Vec3 towards) {
    const Vec3 half = (to - from) * 0.5f;
    const float reach = std::sqrt(std::max(0.f, partLength * partLength - dot(half, half)));
    const Vec3 along = unit(half);
    return from + half + unit(towards - along * dot(towards, along)) * reach;
}

void addWheel(Sculptor& s, Vec3 hub, float turn, bool steers) {
    constexpr int kSegments = 18, kSpokes = 10;
    constexpr float kRadius = 11.f, kHalfWidth = 1.5f;
    s.sprung = false;
    auto at = [&](float angle, float radius, float side) {
        const Vec3 p{hub.x + std::cos(angle) * radius, hub.y + side, hub.z + std::sin(angle) * radius};
        return steers ? s.steered(p) : p;
    };
    for (int i = 0; i < kSegments; ++i) {
        const float a = 2.f * kPi * i / kSegments, b = 2.f * kPi * (i + 1) / kSegments;
        s.face({at(a, kRadius, -kHalfWidth), at(b, kRadius, -kHalfWidth), at(b, kRadius, kHalfWidth), at(a, kRadius, kHalfWidth)}, kTyre);
        for (float side : {-kHalfWidth, kHalfWidth}) {
            s.face({at(a, kRadius, side), at(b, kRadius, side), at(b, kRadius - 2.f, side), at(a, kRadius - 2.f, side)}, shade(kTyre, 1.25f));
            s.face({at(a, kRadius - 2.f, side), at(b, kRadius - 2.f, side), at(b, kRadius - 3.f, side), at(a, kRadius - 3.f, side)}, kSteel);
        }
    }
    for (int i = 0; i < kSpokes; ++i) {
        const float a = turn + 2.f * kPi * i / kSpokes;
        s.bar(at(a, 1.f, 0.f), at(a, kRadius - 2.6f, 0.f), 0.38f, sf::Color(205, 210, 218, 210));
    }
    // A reflector on one spoke makes the rolling easy to see
    s.ball(at(turn + 0.3f, kRadius - 5.f, 0.f), 1.1f, sf::Color(255, 140, 40), 0.5f);
    s.bar(at(0.f, 0.f, -2.2f), at(0.f, 0.f, 2.2f), 1.5f, kSteel);
    s.sprung = true;
}

void addMudguard(Sculptor& s, Vec3 hub, float from, float to, float halfWidth, bool steers, sf::Color color, sf::Color edge) {
    constexpr int kSegments = 7;
    constexpr float kRadius = 13.2f;
    auto at = [&](float angle, float side) {
        const Vec3 p{hub.x + std::cos(angle) * kRadius, hub.y + side, hub.z + std::sin(angle) * kRadius};
        return steers ? s.steered(p) : p;
    };
    for (int i = 0; i < kSegments; ++i) {
        const float a = from + (to - from) * i / kSegments, b = from + (to - from) * (i + 1) / kSegments;
        s.face({at(a, -halfWidth), at(b, -halfWidth), at(b, halfWidth), at(a, halfWidth)}, color, 0.6f);
        for (float side : {-halfWidth, halfWidth}) s.bar(at(a, side), at(b, side), 0.5f, edge, 0.8f);
    }
}

void addCarriage(Sculptor& s, const RickshawPose& pose) {
    const sf::Color dark = shade(pose.body, 0.72f);

    // Floor, seat box, cushion and backrest
    s.box({-24.f, -11.f, 11.f}, {3.f, 11.f, 13.f}, kWood);
    s.box({-25.f, -13.f, 13.f}, {-9.f, 13.f, 21.f}, pose.body);
    s.box({-24.f, -12.f, 21.f}, {-8.f, 12.f, 24.f}, kSeat);
    s.box({-27.f, -13.f, 13.f}, {-24.5f, 13.f, 36.f}, pose.body);
    s.outerFace({{-24.4f, -11.f, 24.f}, {-24.4f, 11.f, 24.f}, {-24.4f, 11.f, 35.f}, {-24.4f, -11.f, 35.f}},
                {1.f, 0.f, 0.f}, shade(kSeat, 0.9f), 0.3f);
    for (float side : {-1.f, 1.f}) {
        s.bar({-24.f, 13.f * side, 28.f}, {-10.f, 13.f * side, 28.f}, 1.1f, kGold);
        s.bar({-10.f, 13.f * side, 28.f}, {-9.f, 13.f * side, 21.f}, 0.9f, kGold);
        s.bar({3.f, 9.f * side, 13.f}, {3.f, 9.f * side, 18.f}, 0.8f, kSteel);
        // Painted stripe along the seat box
        s.outerFace({{-24.f, 13.1f * side, 15.f}, {-10.f, 13.1f * side, 15.f}, {-10.f, 13.1f * side, 17.f}, {-24.f, 13.1f * side, 17.f}},
                    {0.f, side, 0.f}, pose.trim, 0.4f);
        for (int i = 0; i < 3; ++i) {
            const float x = -22.f + 5.f * i;
            s.outerFace({{x, 13.2f * side, 18.f}, {x + 1.7f, 13.2f * side, 19.6f}, {x + 3.4f, 13.2f * side, 18.f}, {x + 1.7f, 13.2f * side, 16.4f}},
                        {0.f, side, 0.f}, kGold, 0.6f);
        }
    }

    // Rickshaw art on the back: a flower between two leaves
    const Vec3 back{-1.f, 0.f, 0.f};
    auto onBack = [](float y, float z) { return Vec3{-27.1f, y, z}; };
    s.outerFace({onBack(-11.f, 14.5f), onBack(11.f, 14.5f), onBack(11.f, 25.f), onBack(-11.f, 25.f)}, back, dark, 7.f);
    for (int i = 0; i < 6; ++i) {
        const float a = kPi / 3.f * i, wide = 0.42f;
        s.outerFace({onBack(0.f, 19.8f), onBack(3.3f * std::cos(a - wide), 19.8f + 3.3f * std::sin(a - wide)),
                     onBack(5.2f * std::cos(a), 19.8f + 5.2f * std::sin(a)), onBack(3.3f * std::cos(a + wide), 19.8f + 3.3f * std::sin(a + wide))},
                    back, i % 2 ? sf::Color(255, 90, 130) : sf::Color(255, 235, 235), 8.f);
    }
    for (float side : {-1.f, 1.f})
        s.outerFace({onBack(6.f * side, 19.8f), onBack(8.3f * side, 22.6f), onBack(10.6f * side, 19.8f), onBack(8.3f * side, 17.f)},
                    back, sf::Color(60, 200, 110), 8.f);

    // Frame under the carriage and the rear axle
    for (float side : {-1.f, 1.f}) s.bar({-22.f, 10.f * side, 10.5f}, {2.f, 5.f * side, 10.5f}, 1.f, kFrame);
    s.bar({-17.f, -15.f, 11.f}, {-17.f, 15.f, 11.f}, 1.2f, kFrame);

    // Folding hood: strips between bent ribs, open at the front
    constexpr int kStrips = 7, kSideStrips = 4;
    constexpr float kHalf = 14.f, kFrom = 2.95f, kUp = 0.80f, kFolded = 2.20f;
    const float to = kUp + (kFolded - kUp) * pose.hoodFold;
    auto rib = [&](int i, float side) {
        const float a = kFrom + (to - kFrom) * i / kStrips;
        return Vec3{-14.f + 14.5f * std::cos(a), side, 26.f + 29.f * std::sin(a)};
    };
    for (int i = 0; i < kStrips; ++i) {
        const Vec3 a = rib(i, -kHalf), b = rib(i + 1, -kHalf), c = rib(i + 1, kHalf), d = rib(i, kHalf);
        const Vec3 outside = (a + c) * 0.5f - Vec3{-14.f, 0.f, 26.f};
        const bool seen = dot(s.direction(outside), kToViewer) > 0.f;
        const sf::Color cloth = i % 2 ? pose.trim : pose.hood;
        s.face({a, b, c, d}, seen ? cloth : shade(cloth, 0.55f), seen ? 0.f : -2.f);
        if (seen && i > 0) {   // a row of little diamonds
            for (float y : {-8.f, 0.f, 8.f}) {
                const Vec3 m = (a + b) * 0.5f + Vec3{0.f, kHalf + y, 0.f}, up = (b - a) * 0.30f;
                s.face({m - up, m + Vec3{0.f, 1.8f, 0.f}, m + up, m - Vec3{0.f, 1.8f, 0.f}}, i % 2 ? sf::Color(255, 250, 240) : kGold, 0.8f);
            }
        }
    }
    for (float side : {-kHalf, kHalf}) {
        const Vec3 pivot{-14.f, side, 26.f};
        const bool seen = dot(s.direction({0.f, side, 0.f}), kToViewer) > 0.f;
        for (int i = 0; i < kSideStrips; ++i) {
            const sf::Color cloth = i % 2 ? pose.trim : pose.hood;
            s.face({pivot, rib(i, side), rib(i + 1, side)}, seen ? cloth : shade(cloth, 0.55f), seen ? 1.f : -3.f);
        }
        for (int i = 0; i < kStrips; ++i) s.bar(rib(i, side), rib(i + 1, side), 0.8f, kGold, 1.2f);
        s.bar(pivot, rib(kStrips, side), 0.7f, kSteel, 1.2f);
        s.bar(pivot, rib(kSideStrips, side), 0.6f, kSteel, 1.2f);
    }
    s.bar(rib(kStrips, -kHalf), rib(kStrips, kHalf), 1.1f, kGold, 1.2f);
}

void addHead(Sculptor& s, Vec3 at, sf::Color skin, sf::Color hair) {
    s.ball(at, 5.f, skin);
    s.ball(at + Vec3{-2.4f, 0.f, 1.9f}, 4.9f, hair, -1.1f);
    for (float side : {-1.f, 1.f}) s.ball(at + Vec3{4.2f, 2.f * side, 0.3f}, 0.95f, hair, 0.3f);   // eyes
}

void addPassenger(Sculptor& s) {
    const sf::Color skin(235, 205, 175), shirt(200, 60, 70), trousers(50, 60, 110), hair(45, 32, 28);
    for (float side : {-1.f, 1.f}) {
        const Vec3 hip{-17.f, 3.2f * side, 26.f}, knee{-7.f, 3.6f * side, 26.f}, foot{-3.f, 3.6f * side, 14.f};
        s.bar(hip, knee, 2.6f, trousers);
        s.bar(knee, foot, 2.3f, 1.9f, trousers);
        s.bar(foot, foot + Vec3{2.5f, 0.f, 0.f}, 1.5f, kFrame);
        const Vec3 shoulder{-18.f, 5.6f * side, 36.5f}, hand{-8.5f, 4.f * side, 28.f};
        const Vec3 elbow = bend(shoulder, hand, 7.4f, {-0.2f, side, -0.6f});
        s.bar(shoulder, elbow, 1.9f, shirt);
        s.bar(elbow, hand, 1.5f, skin);
    }
    s.bar({-17.5f, 0.f, 27.f}, {-18.f, 0.f, 36.f}, 4.8f, 5.4f, shirt);
    addHead(s, {-16.5f, 0.f, 45.f}, skin, hair);
}

void addDriver(Sculptor& s, const RickshawPose& pose) {
    const sf::Color skin(168, 114, 80), vest(240, 238, 228), lungi(38, 120, 112), scarf(214, 52, 52), hair(28, 22, 22);
    const float e = pose.effort;
    const float sway = std::sin(pose.pedalTurn) * (0.5f + 2.2f * e);
    const Vec3 hips{4.5f + 3.f * e, sway, 28.f + 3.5f * e};
    const Vec3 chest{11.f + 4.5f * e, sway * 0.6f, 41.f + 2.f * e};

    for (float side : {-1.f, 1.f}) {
        // Legs follow the pedals
        const float a = pose.pedalTurn + (side > 0.f ? 0.f : kPi);
        const Vec3 pedal{8.f + 4.6f * std::cos(a), 4.6f * side, 11.f - 4.6f * std::sin(a)};
        const Vec3 hip = hips + Vec3{0.f, 2.6f * side, -0.5f}, ankle = pedal + Vec3{-0.8f, 0.f, 2.2f};
        const Vec3 knee = bend(hip, ankle, 11.6f, {1.f, 0.25f * side, 0.35f});
        s.bar({8.f, 2.2f * side, 11.f}, {pedal.x, 2.2f * side, pedal.z}, 0.8f, kSteel);
        s.bar(pedal + Vec3{0.f, -2.f * side, 0.f}, pedal + Vec3{0.f, 1.2f * side, 0.f}, 1.f, kFrame);
        s.bar(hip, knee, 3.4f, 2.9f, lungi);
        s.bar(knee, ankle, 1.9f, 1.5f, skin);
        s.bar(ankle + Vec3{-0.8f, 0.f, -0.8f}, ankle + Vec3{2.6f, 0.f, -1.2f}, 1.2f, shade(skin, 0.6f));

        const Vec3 shoulder = chest + Vec3{-0.5f, 5.2f * side, -0.6f};
        const Vec3 grip = s.steered({15.5f, 8.6f * side, 31.5f});
        const Vec3 elbow = bend(shoulder, grip, 7.6f, {-0.5f, 0.8f * side, -0.4f});
        s.bar(shoulder, elbow, 1.8f, skin);
        s.bar(elbow, grip, 1.5f, skin);
        s.ball(grip, 1.7f, skin);
    }
    s.bar(hips, chest, 4.5f, 5.1f, vest);
    s.bar(hips + Vec3{-0.5f, 0.f, -1.f}, hips + Vec3{1.f, 0.f, 1.5f}, 4.7f, lungi);
    s.bar(chest + Vec3{0.f, -3.4f, 3.4f}, chest + Vec3{0.f, 3.4f, 3.4f}, 1.9f, scarf);
    s.bar(chest + Vec3{3.2f, 3.2f, 3.f}, chest + Vec3{3.f, 3.f, -5.f}, 1.3f, 1.6f, scarf, 1.f);
    addHead(s, chest + Vec3{2.6f, 0.f, 9.2f}, skin, hair);
}

void addFront(Sculptor& s, const RickshawPose& pose) {
    // Frame tubes and saddle
    const Vec3 crank{8.f, 0.f, 11.f}, post{3.5f, 0.f, 23.f}, head{20.f, 0.f, 25.f};
    s.bar(crank, {-17.f, 0.f, 11.f}, 0.7f, shade(kSteel, 0.6f));     // chain
    s.bar(crank, post, 1.2f, pose.trim);
    s.bar(crank, head, 1.3f, pose.trim);
    s.bar(post, head, 1.2f, pose.trim);
    s.bar(crank, {2.f, 0.f, 11.f}, 1.3f, kFrame);
    s.bar({1.5f, 0.f, 25.f}, {6.5f, 0.f, 25.5f}, 2.6f, 1.6f, sf::Color(48, 40, 40));

    // Fork, handlebar, lamp and bell
    const Vec3 top = s.steered({19.f, 0.f, 30.f});
    s.bar(s.steered({21.f, 0.f, 23.f}), top, 1.2f, kSteel);
    for (float side : {-1.f, 1.f}) {
        s.bar(s.steered({21.5f, 2.6f * side, 23.5f}), s.steered({27.f, 2.6f * side, 11.f}), 0.9f, kSteel);
        s.bar(top, s.steered({18.5f, 6.f * side, 32.f}), 0.9f, kSteel);
        s.bar(s.steered({18.5f, 6.f * side, 32.f}), s.steered({14.5f, 9.f * side, 31.5f}), 1.1f, kFrame);
    }
    s.ball(s.steered({19.5f, 3.6f, 32.6f}), 1.4f, kGold, 0.5f);
    s.bar(s.steered({22.f, 0.f, 26.5f}), s.steered({24.5f, 0.f, 26.5f}), 2.f, 2.4f, kSteel);
    s.ball(s.steered({25.2f, 0.f, 26.5f}), 2.f, blend(sf::Color(255, 246, 200), sf::Color(255, 226, 120), pose.lamp), 0.6f);
}

// Light on the road ahead, brightest near the lamp
void addBeam(sf::VertexArray& out, const Sculptor& s, const RickshawPose& pose) {
    if (pose.lamp <= 0.f) return;
    constexpr int kRays = 10;
    constexpr float kReach = 190.f, kSpread = 0.36f;
    const Vec3 lamp = s.world(s.steered({30.f, 0.f, 0.f}));
    const sf::Vector2f from = pose.position + sf::Vector2f(lamp.x, lamp.y);
    const float aim = pose.heading + pose.steer * 0.7f;
    for (int i = 0; i < kRays; ++i) {
        auto ray = [&](int n) { return sf::Vector2f(std::cos(aim - kSpread + 2.f * kSpread * n / kRays), std::sin(aim - kSpread + 2.f * kSpread * n / kRays)); };
        auto light = [&](int n, float k) {
            const float edge = 1.f - std::fabs(2.f * n / kRays - 1.f);   // soft at both sides
            return sf::Color(255, 238, 170, (std::uint8_t)(150.f * pose.lamp * k * edge));
        };
        const sf::Vector2f a = ray(i), b = ray(i + 1);
        out.append({from, sf::Color(255, 238, 170, (std::uint8_t)(150.f * pose.lamp))});
        out.append({from + a * (kReach * 0.45f), light(i, 0.65f)});
        out.append({from + b * (kReach * 0.45f), light(i + 1, 0.65f)});
        out.append({from + a * (kReach * 0.45f), light(i, 0.65f)});
        out.append({from + a * kReach, light(i, 0.f)});
        out.append({from + b * kReach, light(i + 1, 0.f)});
        out.append({from + a * (kReach * 0.45f), light(i, 0.65f)});
        out.append({from + b * kReach, light(i + 1, 0.f)});
        out.append({from + b * (kReach * 0.45f), light(i + 1, 0.65f)});
    }
}

}

void RickshawPose::paint(int index) {
    struct Paint { sf::Color body, hood, trim; };
    static const Paint paints[] = {
        {{255, 215, 0}, {100, 150, 200}, {200, 150, 50}},       // Classic Yellow
        {{60, 160, 255}, {200, 230, 250}, {40, 90, 160}},       // Crystal Blue
        {{235, 60, 60}, {255, 230, 190}, {150, 30, 30}},        // Racing Red
        {{233, 150, 104}, {255, 255, 200}, {190, 110, 60}},     // Royal Gold
        {{70, 70, 90}, {150, 160, 190}, {45, 45, 60}},          // Night Shadow
    };
    const Paint& chosen = paints[index >= 0 && index < 5 ? index : 4];
    body = chosen.body;
    hood = chosen.hood;
    trim = chosen.trim;
}

void drawRickshaw(sf::RenderTarget& target, const RickshawPose& pose) {
    Sculptor s(pose);
    sf::VertexArray out(sf::PrimitiveType::Triangles);
    s.shadow(out);
    addBeam(out, s, pose);

    const Vec3 front{27.f, 0.f, 11.f};
    addWheel(s, {-17.f, -15.f, 11.f}, pose.wheelTurn, false);
    addWheel(s, {-17.f, 15.f, 11.f}, pose.wheelTurn, false);
    addWheel(s, front, pose.wheelTurn, true);
    for (float side : {-15.f, 15.f}) addMudguard(s, {-17.f, side, 11.f}, 0.5f, 2.9f, 2.6f, false, pose.body, kGold);
    addMudguard(s, front, 0.9f, 2.9f, 2.2f, true, pose.trim, kGold);
    addCarriage(s, pose);
    addFront(s, pose);
    addDriver(s, pose);
    if (pose.passenger) addPassenger(s);

    s.paint(out);
    target.draw(out);
}

}
