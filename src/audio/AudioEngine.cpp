#include "audio/AudioEngine.hpp"

#include "audio/Synth.hpp"

#include <SFML/Audio/Listener.hpp>

#include <algorithm>

namespace sgc::audio {

namespace {
constexpr float LoopFadeTime = 0.2f;

sf::SoundBuffer makeBuffer(const synth::Samples& samples)
{
    sf::SoundBuffer buffer;
    if (!buffer.loadFromSamples(samples.data(), samples.size(), 1, synth::SampleRate, {sf::SoundChannel::Mono}))
        return {};
    return buffer;
}
} // namespace

AudioEngine::AudioEngine()
{
    using namespace synth;
    const Samples sfx[] = {chevronEngage(), chevronLock(), chevronFail(), ringStop(), kawoosh(), horizonClose(),
                           irisClose(),     irisOpen(),    irisImpact(),  dhdKey(),  errorBuzz(),
                           breaker()};
    for (std::size_t i = 0; i < SfxCount; ++i) {
        m_sfxBuffers[i] = makeBuffer(sfx[i]);
        auto& voices = m_sfxVoices.emplace_back();
        for (std::size_t v = 0; v < Voices; ++v)
            voices.emplace_back(m_sfxBuffers[i]);
    }
    const Samples loops[] = {ringRoll(), horizonHum(), alarm(), generatorHum()};
    for (std::size_t i = 0; i < LoopCount; ++i) {
        m_loopBuffers[i] = makeBuffer(loops[i]);
        auto& sound = m_loops.emplace_back(m_loopBuffers[i]);
        sound.setLooping(true);
        sound.setVolume(0.f);
    }
    applyVolume();
}

void AudioEngine::play(Sfx sfx)
{
    auto& voices = m_sfxVoices[static_cast<std::size_t>(sfx)];
    // A free voice, or else the one that has played the longest.
    auto voice = std::ranges::find_if(voices, [](const sf::Sound& s) { return s.getStatus() != sf::Sound::Status::Playing; });
    if (voice == voices.end())
        voice = std::ranges::max_element(voices, {}, [](const sf::Sound& s) { return s.getPlayingOffset(); });
    voice->stop();
    voice->play();
}

void AudioEngine::setLoop(Loop loop, bool on)
{
    const auto i = static_cast<std::size_t>(loop);
    if (on && m_loops[i].getStatus() != sf::Sound::Status::Playing)
        m_loops[i].play();
    m_loopOn[i] = on;
}

void AudioEngine::update(float dt)
{
    for (std::size_t i = 0; i < LoopCount; ++i) {
        const float target = m_loopOn[i] ? 1.f : 0.f;
        const float step = dt / LoopFadeTime;
        m_loopLevel[i] = target > m_loopLevel[i] ? std::min(target, m_loopLevel[i] + step)
                                                 : std::max(target, m_loopLevel[i] - step);
        m_loops[i].setVolume(100.f * m_loopLevel[i]);
        if (m_loopLevel[i] <= 0.f && m_loops[i].getStatus() == sf::Sound::Status::Playing)
            m_loops[i].stop();
    }
}

void AudioEngine::setVolume(float volume)
{
    m_volume = std::clamp(volume, 0.f, 100.f);
    applyVolume();
}

void AudioEngine::setMuted(bool muted)
{
    m_muted = muted;
    applyVolume();
}

void AudioEngine::applyVolume()
{
    sf::Listener::setGlobalVolume(m_muted ? 0.f : m_volume);
}

} // namespace sgc::audio
