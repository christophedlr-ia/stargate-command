#pragma once

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>

#include <array>
#include <cstddef>
#include <vector>

namespace sgc::audio {

/// Plays the synthesized sounds: one-shot effects (with a few voices each so
/// they can overlap) and loops that fade in and out.
class AudioEngine {
public:
    enum class Sfx {
        ChevronEngage,
        ChevronLock,
        ChevronFail,
        RingStop,
        Kawoosh,
        HorizonClose,
        IrisClose,
        IrisOpen,
        IrisImpact,
        DhdKey,
        ErrorBuzz,
        Breaker,
        Count
    };
    enum class Loop { RingRoll, HorizonHum, Alarm, GeneratorHum, Count };

    AudioEngine();

    void play(Sfx sfx);
    void setLoop(Loop loop, bool on);
    void update(float dt);

    /// Master volume, 0 to 100.
    void setVolume(float volume);
    [[nodiscard]] float volume() const { return m_volume; }
    void setMuted(bool muted);
    [[nodiscard]] bool isMuted() const { return m_muted; }

private:
    static constexpr std::size_t Voices = 3;
    static constexpr std::size_t SfxCount = static_cast<std::size_t>(Sfx::Count);
    static constexpr std::size_t LoopCount = static_cast<std::size_t>(Loop::Count);

    void applyVolume();

    std::array<sf::SoundBuffer, SfxCount> m_sfxBuffers;
    std::array<sf::SoundBuffer, LoopCount> m_loopBuffers;
    std::vector<std::vector<sf::Sound>> m_sfxVoices;
    std::vector<sf::Sound> m_loops;
    std::array<float, LoopCount> m_loopLevel{}; // current fade level, 0 to 1
    std::array<bool, LoopCount> m_loopOn{};
    float m_volume = 70.f;
    bool m_muted = false;
};

} // namespace sgc::audio
