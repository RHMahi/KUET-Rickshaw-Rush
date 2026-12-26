#include "doctest.h"
#include "../include/SoundSynth.h"
#include <algorithm>
#include <cstdlib>

using namespace KUET;
using SoundSynth::Samples;

namespace {
    int loudest(Samples::const_iterator from, Samples::const_iterator to) {
        int peak = 0;
        for (; from != to; ++from) peak = std::max(peak, std::abs((int)*from));
        return peak;
    }
    int loudest(const Samples& s) { return loudest(s.begin(), s.end()); }

    int biggestStep(const Samples& s) {
        int step = 0;
        for (std::size_t i = 1; i < s.size(); ++i) step = std::max(step, std::abs(s[i] - s[i - 1]));
        return step;
    }
    // Average loudness of one slice of a sound
    double level(const Samples& s, std::size_t from, std::size_t count) {
        double sum = 0;
        for (std::size_t i = from; i < from + count; ++i) sum += (double)s[i] * s[i];
        return sum / count;
    }
}

TEST_CASE("the loops run on without a click or a gap at the seam") {
    for (const Samples& loop : {SoundSynth::rideLoop(), SoundSynth::windLoop(), SoundSynth::rainLoop()}) {
        REQUIRE(loop.size() > SoundSynth::SampleRate);
        CHECK(std::abs(loop.front() - loop.back()) < biggestStep(loop));

        // Tyres and wind never fall silent, not even around the seam
        const std::size_t slice = SoundSynth::SampleRate / 50;
        double quietest = 1e18, sum = 0;
        const std::size_t slices = loop.size() / slice;
        for (std::size_t i = 0; i < slices; ++i) {
            const double l = level(loop, i * slice, slice);
            quietest = std::min(quietest, l);
            sum += l;
        }
        CHECK(quietest > 0.05 * sum / slices);
        CHECK(level(loop, 0, slice) > 0.15 * sum / slices);
        CHECK(level(loop, loop.size() - slice, slice) > 0.15 * sum / slices);
    }
}

TEST_CASE("effects start and end in silence and never clip") {
    for (const Samples& s : {SoundSynth::click(), SoundSynth::success(), SoundSynth::error(), SoundSynth::bell(),
                             SoundSynth::bump(), SoundSynth::turbo(), SoundSynth::fanfare(),
                             SoundSynth::thunder(), SoundSynth::shutter()}) {
        REQUIRE(s.size() > 1000);
        CHECK(std::abs((int)s.front()) < 400);
        CHECK(std::abs((int)s.back()) < 100);
        CHECK(loudest(s) > 15000);
        CHECK(loudest(s) < 32000);
        CHECK(loudest(s.end() - 200, s.end()) < loudest(s) / 10);
    }
}

TEST_CASE("sounds are the same every time") {
    CHECK(SoundSynth::rideLoop() == SoundSynth::rideLoop());
    CHECK(SoundSynth::bump() == SoundSynth::bump());
}
