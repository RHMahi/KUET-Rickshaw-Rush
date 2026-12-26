#include "../include/SoundSynth.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace KUET {
namespace SoundSynth {

    namespace {
        constexpr double Tau = 6.28318530717958647692;
        constexpr double Rate = SampleRate;

        // The same "random" numbers on every machine, so every build sounds alike
        class Random {
        public:
            explicit Random(std::uint32_t seed) : state(seed) {}
            double next() {                       // -1 to 1
                state ^= state << 13;
                state ^= state >> 17;
                state ^= state << 5;
                return state / 2147483647.5 - 1.0;
            }
            double between(double low, double high) { return low + (high - low) * (next() + 1.0) / 2.0; }
        private:
            std::uint32_t state;
        };

        // Lets one band of a noise through; the band can move while it plays
        class BandPass {
        public:
            BandPass(double centre, double q) { tune(centre, q); }
            void tune(double centre, double q) {
                g = std::tan(Tau / 2.0 * std::min(centre, Rate * 0.45) / Rate);
                k = 1.0 / q;
                a = 1.0 / (1.0 + g * (g + k));
            }
            double operator()(double in) {
                const double v3 = in - s2;
                const double v1 = a * s1 + g * a * v3;
                const double v2 = s2 + g * v1;
                s1 = 2.0 * v1 - s1;
                s2 = 2.0 * v2 - s2;
                return k * v1;
            }
        private:
            double g = 0, k = 1, a = 1, s1 = 0, s2 = 0;
        };

        // Sounds are mixed on a track. On a loop, whatever runs past the end goes on
        // at the start, which leaves no seam.
        class Track {
        public:
            Track(double seconds, bool loops) : mix((std::size_t)(seconds * Rate)), loops(loops) {}

            double length() const { return mix.size() / Rate; }

            void add(std::size_t at, double value) {
                if (at >= mix.size()) {
                    if (!loops) return;
                    at %= mix.size();
                }
                mix[at] += value;
            }

            // A struck tone that rings out; `decay` is how fast, per second
            void tone(double at, double frequency, double gain, double decay, double attack = 0.002) {
                const std::size_t first = (std::size_t)(at * Rate);
                const std::size_t count = (std::size_t)((attack + 7.0 / decay) * Rate);
                for (std::size_t i = 0; i < count; ++i) {
                    const double t = i / Rate;
                    add(first + i, gain * std::sin(Tau * frequency * t) * std::exp(-decay * t) * std::min(1.0, t / attack));
                }
            }

            // A burst of filtered noise: ticks, scrapes and rattles
            void tick(double at, double centre, double q, double gain, double decay, Random& random) {
                BandPass band(centre, q);
                const std::size_t first = (std::size_t)(at * Rate);
                const std::size_t count = (std::size_t)(7.0 / decay * Rate);
                for (std::size_t i = 0; i < count; ++i) {
                    const double t = i / Rate;
                    add(first + i, gain * band(random.next()) * std::exp(-decay * t) * std::min(1.0, t / 0.0005));
                }
            }

            // Steady noise all along a loop, shaped by level(0..1). The filter runs
            // around twice, so that it is already moving when the loop starts.
            template <class Level>
            void noise(double centre, double q, Random& random, Level level) {
                std::vector<double> white(mix.size());
                for (double& w : white) w = random.next();
                BandPass band(centre, q);
                for (double w : white) band(w);
                for (std::size_t i = 0; i < mix.size(); ++i)
                    mix[i] += band(white[i]) * level((double)i / mix.size());
            }

            // Scales the loudest moment to `peak` and, unless it loops, fades the last bit out
            Samples finish(double peak) {
                if (!loops) {
                    const std::size_t fade = std::min(mix.size(), (std::size_t)(0.02 * Rate));
                    for (std::size_t i = 0; i < fade; ++i) mix[mix.size() - 1 - i] *= (double)i / fade;
                }
                double loudest = 1e-9;
                for (double v : mix) loudest = std::max(loudest, std::abs(v));
                Samples out;
                out.reserve(mix.size());
                for (double v : mix) out.push_back((std::int16_t)std::lround(v / loudest * peak * 32767.0));
                return out;
            }

        private:
            std::vector<double> mix;
            bool loops;
        };

        // The hammer inside a rickshaw bell hits its dome in quick turns: "kring"
        void ringBell(Track& track, double at, double gain) {
            const double partials[][3] = {   // frequency, gain, decay
                {2093, 0.70, 9}, {3520, 0.60, 12}, {4699, 0.40, 16}, {6272, 0.22, 22}, {8372, 0.08, 30}};
            for (int hit = 0; hit < 8; ++hit)
                for (const auto& p : partials)
                    track.tone(at + hit * 0.036, p[0] * (hit % 2 ? 1.004 : 1.0), gain * p[1] * (hit % 2 ? 0.6 : 1.0), p[2], 0.001);
        }

        // A mellow, struck note for melodies
        void chime(Track& track, double at, double frequency, double gain, double decay) {
            track.tone(at, frequency, gain, decay, 0.004);
            track.tone(at, frequency * 2.0, gain * 0.30, decay * 1.8, 0.004);
            track.tone(at, frequency * 3.99, gain * 0.12, decay * 4.0, 0.002);
        }
    }

    Samples rideLoop() {
        Track track(4.0, true);
        Random random(777);
        constexpr int Turns = 5;             // of the pedals in one loop
        constexpr int LinksPerTurn = 10;     // chain links that are heard in a turn

        // The driver pushes twice a turn, and everything works a little harder then
        auto push = [](double p) { return 0.5 - 0.5 * std::cos(Tau * 2.0 * Turns * p); };

        // Tyres on asphalt
        track.noise(420.0, 0.7, random, [&](double p) { return 0.17 + 0.05 * push(p); });
        track.noise(1500.0, 0.8, random, [&](double p) { return 0.018 + 0.010 * push(p); });

        // Chain links dropping onto the sprocket
        constexpr int Links = Turns * LinksPerTurn;
        for (int i = 0; i < Links; ++i) {
            const double p = (double)i / Links;
            const double at = p * track.length() + random.between(0.0, 0.006);
            const double gain = (0.35 + 0.65 * push(p)) * random.between(0.6, 1.0);
            track.tick(at, random.between(2500, 3300), 2.2, 0.62 * gain, 210, random);
            track.tone(at, random.between(1750, 1950), 0.035 * gain, 130, 0.001);
        }

        // The wooden body gives a little with every push
        for (int i = 0; i < 2 * Turns; ++i) {
            const double at = (i + 0.45) / (2.0 * Turns) * track.length() + random.between(0.0, 0.02);
            const double gain = random.between(0.4, 1.0);
            track.tone(at, random.between(135, 160), 0.11 * gain, 34, 0.012);
            track.tick(at, random.between(620, 760), 5.0, 0.16 * gain, 45, random);
        }

        // The bell trembles on the handlebar now and then
        for (double at : {0.93, 2.71, 3.08}) {
            track.tone(at, 2093, 0.012, 14, 0.003);
            track.tone(at, 3520, 0.009, 18, 0.003);
        }
        return track.finish(0.8);
    }

    Samples windLoop() {
        Track track(5.0, true);
        Random random(4242);
        // Two slow swells, so the loop doesn't pulse
        track.noise(360.0, 0.6, random, [](double p) { return 0.8 + 0.2 * std::sin(Tau * p); });
        track.noise(1100.0, 0.9, random, [](double p) { return 0.22 + 0.10 * std::sin(Tau * (2.0 * p + 0.3)); });
        return track.finish(0.8);
    }

    Samples rainLoop() {
        Track track(4.0, true);
        Random random(2024);
        track.noise(5200.0, 0.5, random, [](double p) { return 0.55 + 0.08 * std::sin(Tau * p); });
        track.noise(900.0, 0.6, random, [](double p) { return 0.30 + 0.05 * std::sin(Tau * (p + 0.4)); });
        // Single drops on the hood
        for (int i = 0; i < 90; ++i) {
            const double at = random.between(0.0, track.length()), gain = random.between(0.1, 0.45);
            track.tick(at, random.between(1400, 3800), 4.0, gain, random.between(150, 260), random);
        }
        return track.finish(0.7);
    }

    Samples click() {
        Track track(0.09, false);
        Random random(11);
        track.tone(0.0, 880.0, 0.9, 75, 0.0015);
        track.tone(0.0, 1960.0, 0.35, 130, 0.001);
        track.tick(0.0, 3200, 1.0, 0.5, 400, random);
        return track.finish(0.6);
    }

    Samples success() {
        Track track(0.85, false);
        const double notes[] = {523.25, 659.25, 783.99};
        for (int i = 0; i < 3; ++i) chime(track, i * 0.085, notes[i], 0.8, i == 2 ? 6.0 : 9.0);
        return track.finish(0.7);
    }

    Samples error() {
        Track track(0.45, false);
        for (int i = 0; i < 2; ++i) {
            const double frequency = i ? 196.0 : 246.94;
            track.tone(i * 0.13, frequency, 0.9, 13, 0.006);
            track.tone(i * 0.13, frequency * 2.0, 0.40, 18, 0.006);
            track.tone(i * 0.13, frequency * 3.0, 0.22, 24, 0.006);
        }
        return track.finish(0.75);
    }

    Samples bell() {
        Track track(1.1, false);
        ringBell(track, 0.0, 0.8);
        ringBell(track, 0.40, 1.0);
        return track.finish(0.6);
    }

    Samples bump() {
        Track track(0.55, false);
        Random random(99);
        // The wheel drops: a thud whose pitch falls
        double phase = 0.0;
        for (std::size_t i = 0; i < (std::size_t)(0.45 * Rate); ++i) {
            const double t = i / Rate;
            phase += (58.0 + 90.0 * std::exp(-22.0 * t)) / Rate;
            track.add(i, std::tanh(2.2 * std::sin(Tau * phase)) * std::exp(-11.0 * t) * std::min(1.0, t / 0.002));
        }
        track.tick(0.0, 900, 0.8, 1.1, 45, random);
        // Then the loose metal settles
        for (int i = 0; i < 5; ++i) {
            const double at = 0.05 + i * 0.047 + random.between(0.0, 0.012), gain = 0.5 * std::pow(0.68, i);
            track.tick(at, random.between(2300, 3600), 3.0, gain, 95, random);
            track.tone(at, random.between(1300, 1700), 0.12 * gain, 60, 0.001);
        }
        return track.finish(0.9);
    }

    Samples turbo() {
        constexpr double Length = 1.0;
        Track track(Length, false);
        Random random(12345);
        BandPass air(300, 1.1);
        double phase = 0.0;
        for (std::size_t i = 0; i < (std::size_t)(Length * Rate); ++i) {
            const double p = i / Rate / Length;
            air.tune(280.0 * std::pow(9.0, std::min(1.0, p * 1.35)), 1.1);
            const double swell = p < 0.55 ? std::pow(p / 0.55, 1.6) : std::pow((1.0 - p) / 0.45, 1.8);
            phase += 150.0 * std::pow(2.0, 1.6 * p) / Rate;
            track.add(i, swell * (1.5 * air(random.next()) + 0.22 * std::sin(Tau * phase) + 0.08 * std::sin(2.0 * Tau * phase)));
        }
        // Chain links, closer and closer together
        for (double at = 0.02, gap = 0.085; at < 0.8; at += gap, gap = std::max(0.022, gap * 0.88))
            track.tick(at, 2300 + 1800 * at, 2.5, 0.30 + 0.25 * std::min(at, 0.5), 170, random);
        return track.finish(0.75);
    }

    Samples fanfare() {
        Track track(2.0, false);
        const double notes[] = {523.25, 659.25, 783.99, 1046.50};
        for (int i = 0; i < 4; ++i) chime(track, i * 0.13, notes[i], 0.7, i == 3 ? 3.2 : 8.0);
        for (int i = 0; i < 3; ++i) chime(track, 0.39, notes[i] / (i == 2 ? 2.0 : 1.0), 0.32, 3.2);
        ringBell(track, 0.62, 0.16);
        ringBell(track, 0.98, 0.20);
        return track.finish(0.75);
    }

    Samples thunder() {
        constexpr double Length = 3.4;
        Track track(Length, false);
        Random random(31415);
        BandPass low(70, 0.7), rumble(170, 0.6), crack(1400, 0.6);
        for (std::size_t i = 0; i < (std::size_t)(Length * Rate); ++i) {
            const double t = i / Rate, rise = std::min(1.0, t / 0.03);
            // The roll comes back a few times, weaker each time
            const double roll = std::exp(-1.3 * t) * (1.0 + 0.6 * std::sin(Tau * 1.7 * t) * std::sin(Tau * 0.6 * t + 1.0));
            const double white = random.next();
            track.add(i, rise * (roll * (3.4 * low(white) + 1.7 * rumble(white)) + 0.8 * std::exp(-9.0 * t) * crack(white)));
        }
        return track.finish(0.9);
    }

    Samples shutter() {
        Track track(0.32, false);
        Random random(808);
        track.tick(0.0, 3400, 1.2, 1.0, 260, random);
        track.tone(0.0, 1250.0, 0.35, 150, 0.001);
        for (int i = 0; i < 7; ++i) track.tick(0.045 + i * 0.011, 2200 + 120 * i, 4.0, 0.16, 300, random);
        track.tick(0.135, 2500, 1.2, 0.85, 220, random);
        track.tone(0.135, 900.0, 0.30, 130, 0.001);
        return track.finish(0.75);
    }
}
}
