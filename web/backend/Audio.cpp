// Web Audio implementation of web/include/SFML/Audio.hpp.
#include <SFML/Audio.hpp>

#include <emscripten.h>

// clang-format off
EM_JS(void, web_audio_init, (), {
    if (Module.gameAudio) return;
    const ctx = new (window.AudioContext || window.webkitAudioContext)();
    const audio = { ctx, buffers: new Map(), sounds: new Map(), music: new Map(), nextId: 1 };
    Module.gameAudio = audio;

    // Browsers keep audio silent until the player presses a key or clicks.
    const unlock = () => {
        if (ctx.state === 'suspended' && !document.hidden) ctx.resume();
        for (const m of audio.music.values())
            if (m.wanted && m.el.paused && !document.hidden) m.el.play().catch(() => {});
    };
    for (const type of ['keydown', 'pointerdown', 'touchend'])
        window.addEventListener(type, unlock, true);

    // The game loop stops in a hidden tab, so the sound stops with it.
    document.addEventListener('visibilitychange', () => {
        if (document.hidden) {
            ctx.suspend();
            for (const m of audio.music.values()) m.el.pause();
        } else unlock();
    });

    audio.stopSound = (s) => {
        if (!s.node) return;
        s.node.onended = null;
        s.node.stop();
        s.node.disconnect();
        s.node = null;
    };
    audio.shutdown = () => {
        for (const s of audio.sounds.values()) audio.stopSound(s);
        for (const m of audio.music.values()) { m.wanted = false; m.el.pause(); }
    };
});

EM_JS(int, web_buffer_create, (const int16_t* samples, int count, int channels, int rate), {
    const audio = Module.gameAudio;
    const frames = Math.max(1, Math.floor(count / channels));
    const buffer = audio.ctx.createBuffer(channels, frames, rate);
    const base = samples >> 1;
    for (let c = 0; c < channels; ++c) {
        const out = buffer.getChannelData(c);
        for (let i = 0; i < frames; ++i) out[i] = HEAP16[base + i * channels + c] / 32768;
    }
    const id = audio.nextId++;
    audio.buffers.set(id, { buffer, refs: 1 });
    return id;
});
EM_JS(void, web_buffer_retain, (int id), {
    const b = Module.gameAudio.buffers.get(id);
    if (b) b.refs++;
});
EM_JS(void, web_buffer_release, (int id), {
    const b = Module.gameAudio.buffers.get(id);
    if (b && --b.refs === 0) Module.gameAudio.buffers.delete(id);
});

EM_JS(int, web_sound_create, (int bufferId), {
    const audio = Module.gameAudio;
    const b = audio.buffers.get(bufferId);
    const gain = audio.ctx.createGain();
    gain.connect(audio.ctx.destination);
    const id = audio.nextId++;
    audio.sounds.set(id, { buffer: b ? b.buffer : null, gain, node: null, loop: false, pitch: 1 });
    return id;
});
EM_JS(void, web_sound_destroy, (int id), {
    const audio = Module.gameAudio, s = audio.sounds.get(id);
    audio.stopSound(s);
    s.gain.disconnect();
    audio.sounds.delete(id);
});
EM_JS(void, web_sound_play, (int id), {
    const audio = Module.gameAudio, s = audio.sounds.get(id);
    audio.stopSound(s);   // like SFML, play() restarts a playing sound
    if (!s.buffer) return;
    const node = audio.ctx.createBufferSource();
    node.buffer = s.buffer;
    node.loop = s.loop;
    node.playbackRate.value = s.pitch;
    node.connect(s.gain);
    node.onended = () => { if (s.node === node) s.node = null; };
    node.start();
    s.node = node;
});
EM_JS(void, web_sound_stop, (int id), {
    Module.gameAudio.stopSound(Module.gameAudio.sounds.get(id));
});
EM_JS(void, web_sound_set_loop, (int id, int loop), {
    const s = Module.gameAudio.sounds.get(id);
    s.loop = !!loop;
    if (s.node) s.node.loop = s.loop;
});
EM_JS(void, web_sound_set_pitch, (int id, float pitch), {
    const s = Module.gameAudio.sounds.get(id);
    s.pitch = pitch;
    if (s.node) s.node.playbackRate.value = pitch;
});
EM_JS(void, web_sound_set_volume, (int id, float volume), {
    Module.gameAudio.sounds.get(id).gain.gain.value = volume / 100;
});
EM_JS(int, web_sound_playing, (int id), {
    return Module.gameAudio.sounds.get(id).node ? 1 : 0;
});

EM_JS(int, web_music_create, (), {
    const audio = Module.gameAudio;
    const el = new Audio();
    el.preload = 'auto';
    const id = audio.nextId++;
    audio.music.set(id, { el, wanted: false });
    return id;
});
EM_JS(void, web_music_destroy, (int id), {
    const audio = Module.gameAudio, m = audio.music.get(id);
    m.el.pause();
    m.el.removeAttribute('src');
    audio.music.delete(id);
});
EM_JS(void, web_music_open, (int id, const char* path), {
    const url = UTF8ToString(path).split('/').map(encodeURIComponent).join('/');
    Module.gameAudio.music.get(id).el.src = url;
});
EM_JS(void, web_music_play, (int id), {
    const m = Module.gameAudio.music.get(id);
    m.wanted = true;
    m.el.play().catch(() => {});   // refused before the first key press; retried in unlock()
});
EM_JS(void, web_music_pause, (int id, int rewind), {
    const m = Module.gameAudio.music.get(id);
    m.wanted = false;
    m.el.pause();
    if (rewind) m.el.currentTime = 0;
});
EM_JS(void, web_music_set_loop, (int id, int loop), {
    Module.gameAudio.music.get(id).el.loop = !!loop;
});
EM_JS(void, web_music_set_volume, (int id, float volume), {
    Module.gameAudio.music.get(id).el.volume = Math.max(0, Math.min(1, volume / 100));
});
EM_JS(int, web_music_status, (int id), {
    const m = Module.gameAudio.music.get(id);
    return m.wanted ? 2 : (m.el.currentTime > 0 ? 1 : 0);
});
// clang-format on

namespace sf
{
SoundBuffer::SoundBuffer(const SoundBuffer& other) : m_id(other.m_id)
{
    if (m_id) web_buffer_retain(m_id);
}

SoundBuffer& SoundBuffer::operator=(const SoundBuffer& other)
{
    if (other.m_id) web_buffer_retain(other.m_id);
    if (m_id) web_buffer_release(m_id);
    m_id = other.m_id;
    return *this;
}

SoundBuffer::~SoundBuffer()
{
    if (m_id) web_buffer_release(m_id);
}

bool SoundBuffer::loadFromSamples(const std::int16_t* samples, std::uint64_t sampleCount, unsigned int channelCount,
                                  unsigned int sampleRate, const std::vector<SoundChannel>&)
{
    if (!samples || !sampleCount || !channelCount || !sampleRate) return false;
    web_audio_init();
    if (m_id) web_buffer_release(m_id);
    m_id = web_buffer_create(samples, static_cast<int>(sampleCount), static_cast<int>(channelCount),
                             static_cast<int>(sampleRate));
    return true;
}

Sound::Sound(const SoundBuffer& buffer)
{
    web_audio_init();
    m_id = web_sound_create(buffer.m_id);
}
Sound::~Sound() { web_sound_destroy(m_id); }
void Sound::play() { web_sound_play(m_id); }
void Sound::stop() { web_sound_stop(m_id); }
void Sound::setLooping(bool loop) { web_sound_set_loop(m_id, loop); }
void Sound::setPitch(float pitch) { web_sound_set_pitch(m_id, pitch); }
void Sound::setVolume(float volume) { web_sound_set_volume(m_id, volume); }
SoundSource::Status Sound::getStatus() const
{
    return web_sound_playing(m_id) ? Status::Playing : Status::Stopped;
}

Music::Music()
{
    web_audio_init();
    m_id = web_music_create();
}
Music::~Music() { web_music_destroy(m_id); }
bool Music::openFromFile(const std::filesystem::path& filename)
{
    web_music_open(m_id, filename.string().c_str());
    return true;   // streamed: a missing file just stays silent
}
void Music::play() { web_music_play(m_id); }
void Music::pause() { web_music_pause(m_id, 0); }
void Music::stop() { web_music_pause(m_id, 1); }
void Music::setLooping(bool loop) { web_music_set_loop(m_id, loop); }
void Music::setVolume(float volume) { web_music_set_volume(m_id, volume); }
SoundSource::Status Music::getStatus() const { return static_cast<Status>(web_music_status(m_id)); }
} // namespace sf
