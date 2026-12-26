#include "../include/Painter.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace KUET {

    namespace {
        constexpr float Pi = 3.14159265f;
        using Point = sf::Vector2f;

        Point onCircle(float angle) { return {std::cos(angle), std::sin(angle)}; }

        // The outline of a rounded rectangle, clockwise from the top left
        std::vector<Point> roundOutline(Point pos, Point size, float radius) {
            constexpr int Steps = 6;
            radius = std::min({radius, size.x / 2.f, size.y / 2.f});
            const Point centres[] = {{pos.x + radius, pos.y + radius}, {pos.x + size.x - radius, pos.y + radius},
                                     {pos.x + size.x - radius, pos.y + size.y - radius}, {pos.x + radius, pos.y + size.y - radius}};
            std::vector<Point> points;
            for (int c = 0; c < 4; ++c)
                for (int i = 0; i <= Steps; ++i)
                    points.push_back(centres[c] + radius * onCircle(Pi + c * Pi / 2.f + i * Pi / 2.f / Steps));
            return points;
        }
    }

    void Painter::corner(Point point, sf::Color color) {
        sf::Vertex v;
        v.position = at.transformPoint(point);
        v.color = color;
        shapes.append(v);
    }

    void Painter::triangle(Point a, Point b, Point c, sf::Color ca, sf::Color cb, sf::Color cc) {
        corner(a, ca);
        corner(b, cb);
        corner(c, cc);
    }

    void Painter::quad(Point a, Point b, Point c, Point d, sf::Color ab, sf::Color cd) {
        triangle(a, b, c, ab, ab, cd);
        triangle(a, c, d, ab, cd, cd);
    }

    void Painter::rect(Point pos, Point size, sf::Color top, sf::Color bottom) {
        quad(pos, {pos.x + size.x, pos.y}, pos + size, {pos.x, pos.y + size.y}, top, bottom);
    }

    void Painter::convex(const std::vector<Point>& points, sf::Color top, sf::Color bottom) {
        float low = points[0].y, high = points[0].y;
        for (const Point& p : points) { low = std::min(low, p.y); high = std::max(high, p.y); }
        auto shade = [&](Point p) { return mixed(top, bottom, high > low ? (p.y - low) / (high - low) : 0.f); };
        for (std::size_t i = 1; i + 1 < points.size(); ++i)
            triangle(points[0], points[i], points[i + 1], shade(points[0]), shade(points[i]), shade(points[i + 1]));
    }

    void Painter::roundRect(Point pos, Point size, float radius, sf::Color top, sf::Color bottom) {
        convex(roundOutline(pos, size, radius), top, bottom);
    }

    void Painter::roundFrame(Point pos, Point size, float radius, float width, sf::Color color) {
        const auto outer = roundOutline(pos, size, radius);
        const auto inner = roundOutline(pos + Point(width, width), size - Point(2.f * width, 2.f * width),
                                        std::max(0.f, radius - width));
        for (std::size_t i = 0; i < outer.size(); ++i) {
            const std::size_t j = (i + 1) % outer.size();
            quad(outer[i], outer[j], inner[j], inner[i], color, color);
        }
    }

    void Painter::ellipse(Point centre, Point radii, sf::Color middle, sf::Color rim) {
        const int steps = std::clamp((int)(std::sqrt(std::max(radii.x, radii.y)) * 5.f), 12, 72);
        auto point = [&](int i) { return centre + onCircle(2.f * Pi * i / steps).componentWiseMul(radii); };
        for (int i = 0; i < steps; ++i) triangle(centre, point(i), point(i + 1), middle, rim, rim);
    }

    void Painter::ring(Point centre, float inner, float outer, sf::Color color, float from, float to) {
        const int steps = std::max(3, (int)(std::sqrt(outer) * 5.f * (to - from) / (2.f * Pi)));
        for (int i = 0; i < steps; ++i) {
            const Point a = onCircle(from + (to - from) * i / steps), b = onCircle(from + (to - from) * (i + 1) / steps);
            quad(centre + outer * a, centre + outer * b, centre + inner * b, centre + inner * a, color, color);
        }
    }

    void Painter::petal(Point base, float angle, float length, float width, sf::Color atBase, sf::Color atTip) {
        constexpr int Steps = 7;
        const Point along = onCircle(angle), across(-along.y, along.x);
        Point left = base, right = base;
        sf::Color shade = atBase;
        for (int i = 1; i <= Steps; ++i) {
            const float t = (float)i / Steps;
            const float half = i == Steps ? 0.f : width / 2.f * std::pow(std::sin(Pi * std::pow(t, 0.8f)), 0.85f);
            const Point middle = base + along * (length * t);
            const Point nextLeft = middle - across * half, nextRight = middle + across * half;
            const sf::Color next = mixed(atBase, atTip, t);
            quad(left, right, nextRight, nextLeft, shade, next);
            left = nextLeft;
            right = nextRight;
            shade = next;
        }
    }

    void Painter::flower(Point centre, float radius, int petals, sf::Color inner, sf::Color outer, sf::Color eye, float turn) {
        for (int i = 0; i < petals; ++i)
            petal(centre, turn + 2.f * Pi * i / petals, radius, radius * 4.2f / petals, inner, outer);
        disc(centre, radius * 0.24f, eye);
    }

    void Painter::stroke(const std::vector<Point>& points, float from, float to, sf::Color color) {
        const std::size_t last = points.size() - 1;
        auto side = [&](std::size_t i) {
            const Point d = points[std::min(i + 1, last)] - points[i ? i - 1 : 0];
            const float length = std::max(0.001f, d.length());
            return Point(-d.y, d.x) / length * ((from + (to - from) * i / last) / 2.f);
        };
        for (std::size_t i = 0; i < last; ++i) {
            const Point a = side(i), b = side(i + 1);
            quad(points[i] - a, points[i] + a, points[i + 1] + b, points[i + 1] - b, color, color);
        }
    }

    void Painter::draw(sf::RenderTarget& target, const sf::RenderStates& states) const { target.draw(shapes, states); }

    std::vector<Point> curve(Point a, Point b, Point c, int steps) {
        std::vector<Point> points;
        for (int i = 0; i <= steps; ++i) {
            const float t = (float)i / steps, u = 1.f - t;
            points.push_back(a * (u * u) + b * (2.f * u * t) + c * (t * t));
        }
        return points;
    }

    sf::Color mixed(sf::Color a, sf::Color b, float share) {
        auto channel = [share](std::uint8_t x, std::uint8_t y) { return (std::uint8_t)std::lround(x + (y - x) * share); };
        return {channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b), channel(a.a, b.a)};
    }

    sf::Color faded(sf::Color color, float alpha) {
        color.a = (std::uint8_t)std::lround(255.f * std::clamp(alpha, 0.f, 1.f));
        return color;
    }
}
