#include "../include/SoundManager.h"
#include "../include/SoundSynth.h"
#include <algorithm>

namespace {
    sf::SoundBuffer toBuffer(const KUET::SoundSynth::Samples& samples) {
        sf::SoundBuffer buffer;
        (void)buffer.loadFromSamples(samples.data(), samples.size(), 1, KUET::SoundSynth::SampleRate,
                                     {sf::SoundChannel::Mono});
        return buffer;
    }
}

namespace KUET {

    std::array<sf::SoundBuffer, (size_t)SFX::Count> SoundManager::buffers;
    std::array<std::unique_ptr<sf::Sound>, (size_t)SFX::Count> SoundManager::sounds;
    bool SoundManager::initialized = false;
    float SoundManager::masterVolume = 80.f;

    std::unique_ptr<sf::SoundBuffer> SoundManager::engineBuf;
    std::unique_ptr<sf::Sound> SoundManager::engineSound;
    bool SoundManager::enginePlaying = false;

    std::unique_ptr<sf::SoundBuffer> SoundManager::windBuf;
    std::unique_ptr<sf::Sound> SoundManager::windSound;
    bool SoundManager::windPlaying = false;

    std::unique_ptr<sf::SoundBuffer> SoundManager::rainBuf;
    std::unique_ptr<sf::Sound> SoundManager::rainSound;

    std::unique_ptr<sf::Music> SoundManager::music;

    bool SoundManager::init() {
        if (initialized) return true;

        buffers[(size_t)SFX::Click] = toBuffer(SoundSynth::click());
        buffers[(size_t)SFX::Success] = toBuffer(SoundSynth::success());
        buffers[(size_t)SFX::Error] = toBuffer(SoundSynth::error());
        buffers[(size_t)SFX::Pickup] = toBuffer(SoundSynth::bell());
        buffers[(size_t)SFX::Damage] = toBuffer(SoundSynth::bump());
        buffers[(size_t)SFX::Turbo] = toBuffer(SoundSynth::turbo());
        buffers[(size_t)SFX::Complete] = toBuffer(SoundSynth::fanfare());
        buffers[(size_t)SFX::Thunder] = toBuffer(SoundSynth::thunder());
        buffers[(size_t)SFX::Camera] = toBuffer(SoundSynth::shutter());

        // Set up sound objects (SFML 3.0 Sound has no default ctor)
        for (size_t i = 0; i < (size_t)SFX::Count; ++i) {
            sounds[i] = std::make_unique<sf::Sound>(buffers[i]);
            sounds[i]->setVolume(masterVolume);
        }

        initialized = true;
        return true;
    }

    void SoundManager::play(SFX sfx) {
        if (!initialized) init();
        sounds[(size_t)sfx]->play();
    }

    void SoundManager::setMasterVolume(float v) {
        masterVolume = v;
        for (size_t i = 0; i < (size_t)SFX::Count; ++i) {
            if (sounds[i]) sounds[i]->setVolume(v);
        }
        if (engineSound) engineSound->setVolume(engineVolume());
        if (windSound) windSound->setVolume(windVolume());
        if (rainSound) rainSound->setVolume(rainVolume());
        if (music) music->setVolume(musicVolume());
    }

    // --- Moving rickshaw / ambient layers ---

    float SoundManager::engineVolume() {
        return masterVolume * 0.90f;  // chain and tyres: heard, but below the music
    }

    float SoundManager::windVolume() {
        return masterVolume * 0.22f;  // wind sits at 22% of master
    }

    float SoundManager::rainVolume() { return masterVolume * 0.35f; }

    void SoundManager::startEngine() {
        if (!initialized) init();
        if (!engineBuf) {
            engineBuf = std::make_unique<sf::SoundBuffer>(toBuffer(SoundSynth::rideLoop()));
            engineSound = std::make_unique<sf::Sound>(*engineBuf);
            engineSound->setLooping(true);
        }
        if (!enginePlaying) {
            engineSound->play();
            enginePlaying = true;
        }
        engineSound->setVolume(engineVolume());
        engineSound->setPitch(1.0f);
    }

    void SoundManager::stopEngine() {
        if (enginePlaying && engineSound) engineSound->stop();
        enginePlaying = false;
    }

    void SoundManager::setEngine(float speedFrac, bool boosting) {
        if (!initialized) init();
        if (speedFrac <= 0.001f) {
            stopEngine();
            return;
        }
        if (!enginePlaying) startEngine();  // also restarts it after a stop
        // The pedals turn faster with speed, and boosting is quicker and louder
        const float pitch = 0.6f + 0.45f * speedFrac;
        engineSound->setPitch(boosting ? pitch * 1.2f : pitch);
        engineSound->setVolume(engineVolume() * (0.10f + 0.90f * speedFrac) * (boosting ? 1.25f : 1.0f));
        // Wind blows in gently above half speed
        if (windPlaying) windSound->setVolume(windVolume() * std::clamp(speedFrac * 2.f - 1.f, 0.f, 1.f));
    }

    void SoundManager::startWind() {
        if (!initialized) init();
        if (!windBuf) {
            windBuf = std::make_unique<sf::SoundBuffer>(toBuffer(SoundSynth::windLoop()));
            windSound = std::make_unique<sf::Sound>(*windBuf);
            windSound->setLooping(true);
        }
        if (!windPlaying) {
            windSound->setVolume(0.f);   // setEngine() turns it up with the speed
            windSound->play();
            windPlaying = true;
        }
    }

    void SoundManager::stopWind() {
        if (windPlaying && windSound) windSound->stop();
        windPlaying = false;
    }

    void SoundManager::setRain(bool falling) {
        if (!falling) {
            rainSound.reset();
            return;
        }
        if (rainSound) return;
        if (!initialized) init();
        if (!rainBuf) rainBuf = std::make_unique<sf::SoundBuffer>(toBuffer(SoundSynth::rainLoop()));
        rainSound = std::make_unique<sf::Sound>(*rainBuf);
        rainSound->setLooping(true);
        rainSound->setVolume(rainVolume());
        rainSound->play();
    }

    // --- Background music ---

    float SoundManager::musicVolume() {
        return masterVolume * 0.55f;  // music sits at 55% of master
    }

    bool SoundManager::startMusic(const std::string& path) {
        if (!initialized) init();
        if (!music) {
            music = std::make_unique<sf::Music>();
            if (!music->openFromFile(path)) {
                music.reset();
                return false;
            }
            music->setLooping(true);
            music->setVolume(musicVolume());
        }
        if (music->getStatus() != sf::SoundSource::Status::Playing) {
            music->play();
        }
        return true;
    }

    void SoundManager::stopMusic() {
        if (music && music->getStatus() != sf::SoundSource::Status::Stopped)
            music->stop();
    }

    void SoundManager::setMusicPaused(bool paused) {
        if (!music) return;
        if (paused && music->getStatus() == sf::SoundSource::Status::Playing)
            music->pause();
        else if (!paused && music->getStatus() == sf::SoundSource::Status::Paused)
            music->play();
    }

    bool SoundManager::isMusicPlaying() {
        return music && music->getStatus() == sf::SoundSource::Status::Playing;
    }
}
