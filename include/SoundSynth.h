#ifndef SOUND_SYNTH_H
#define SOUND_SYNTH_H

#include <cstdint>
#include <vector>

namespace KUET {

    // The game's sounds, worked out from code: mono 16-bit samples at 44.1 kHz.
    // Kept apart from SoundManager so they can be tested without a sound card.
    namespace SoundSynth {
        using Samples = std::vector<std::int16_t>;
        constexpr unsigned int SampleRate = 44100;

        // Loops: the last sample runs on into the first
        Samples rideLoop();     // chain, tyres and a creaking frame at cruising speed
        Samples windLoop();
        Samples rainLoop();     // steady rain on the hood and the road

        // One-shot effects: they start and end in silence
        Samples click();        // wooden tap
        Samples success();      // three rising bell notes
        Samples error();        // two soft falling notes
        Samples bell();         // the rickshaw bell, rung twice
        Samples bump();         // wheel in a pothole: thud and rattle
        Samples turbo();        // rising rush of air over a chain spinning up
        Samples fanfare();      // rising notes, a chord and the bell
        Samples thunder();      // a crack, then a long roll
        Samples shutter();      // a camera: two clicks and the whirr between them
    }
}

#endif
