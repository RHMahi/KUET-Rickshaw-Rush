// Web build: the part of SFML's audio API that the game uses, played through
// the browser's Web Audio API (effects) and an <audio> element (music).
// Implemented in web/backend/Audio.cpp.
#pragma once

#include <SFML/System.hpp>

#include <cstdint>
#include <filesystem>
#include <vector>

namespace sf
{
enum class SoundChannel { Unspecified, Mono, FrontLeft, FrontRight };

class SoundSource
{
public:
    enum class Status { Stopped, Paused, Playing };
};

class SoundBuffer
{
public:
    SoundBuffer() = default;
    SoundBuffer(const SoundBuffer& other);
    SoundBuffer& operator=(const SoundBuffer& other);
    ~SoundBuffer();

    [[nodiscard]] bool loadFromSamples(const std::int16_t* samples, std::uint64_t sampleCount,
                                       unsigned int channelCount, unsigned int sampleRate,
                                       const std::vector<SoundChannel>& channelMap);

private:
    friend class Sound;
    int m_id = 0;   // browser-side AudioBuffer, shared between copies
};

class Sound : public SoundSource
{
public:
    explicit Sound(const SoundBuffer& buffer);
    ~Sound();
    Sound(const Sound&) = delete;
    Sound& operator=(const Sound&) = delete;

    void play();
    void stop();
    void setLooping(bool loop);
    void setPitch(float pitch);
    void setVolume(float volume);
    [[nodiscard]] Status getStatus() const;

private:
    int m_id;
};

class Music : public SoundSource
{
public:
    Music();
    ~Music();
    Music(const Music&) = delete;
    Music& operator=(const Music&) = delete;

    [[nodiscard]] bool openFromFile(const std::filesystem::path& filename);
    void play();
    void pause();
    void stop();
    void setLooping(bool loop);
    void setVolume(float volume);
    [[nodiscard]] Status getStatus() const;

private:
    int m_id;
};
} // namespace sf
