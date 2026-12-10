#include "audio/Synth.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <random>

namespace sgc::audio::synth {

namespace {
constexpr float Pi2 = 2.f * std::numbers::pi_v<float>;
constexpr float Rate = static_cast<float>(SampleRate);

/// Float buffer worked on before conversion.
using Buffer = std::vector<float>;

std::size_t frames(float seconds)
{
    return static_cast<std::size_t>(seconds * Rate);
}

/// Deterministic white noise so sounds are identical on every run.
struct Noise {
    std::minstd_rand engine{12345};
    std::uniform_real_distribution<float> dist{-1.f, 1.f};
    float operator()() { return dist(engine); }
};

/// One-pole low-pass filter.
struct LowPass {
    float state = 0.f;
    float process(float input, float cutoff)
    {
        const float a = 1.f - std::exp(-Pi2 * cutoff / Rate);
        state += a * (input - state);
        return state;
    }
};

/// Two-pole resonant band-pass filter: gives noise a metallic pitch.
struct Resonator {
    float y1 = 0.f;
    float y2 = 0.f;
    float process(float input, float hz, float q)
    {
        const float r = std::exp(-std::numbers::pi_v<float> * hz / (q * Rate));
        const float y = (1.f - r) * input + 2.f * r * std::cos(Pi2 * hz / Rate) * y1 - r * r * y2;
        y2 = y1;
        y1 = y;
        return y;
    }
};

/// Exponential decay envelope.
float decay(float t, float time)
{
    return std::exp(-t / time);
}

/// Linear attack, then hold, then linear release over the last `release` s.
float envelope(float t, float length, float attack, float release)
{
    if (t < attack)
        return t / attack;
    if (t > length - release)
        return std::max(0.f, (length - t) / release);
    return 1.f;
}

/// Short fades at both ends so a loop or one-shot never clicks.
void fadeEdges(Buffer& buffer, float seconds = 0.005f)
{
    const std::size_t n = std::min(frames(seconds), buffer.size() / 2);
    for (std::size_t i = 0; i < n; ++i) {
        const float g = static_cast<float>(i) / static_cast<float>(n);
        buffer[i] *= g;
        buffer[buffer.size() - 1 - i] *= g;
    }
}

/// Crossfades the end of a buffer into its beginning for a seamless loop.
void makeLoop(Buffer& buffer, float seconds)
{
    const std::size_t n = std::min(frames(seconds), buffer.size() / 2);
    Buffer looped(buffer.begin(), buffer.end() - static_cast<std::ptrdiff_t>(n));
    for (std::size_t i = 0; i < n; ++i) {
        const float g = static_cast<float>(i) / static_cast<float>(n);
        looped[i] = looped[i] * g + buffer[buffer.size() - n + i] * (1.f - g);
    }
    buffer = std::move(looped);
}

Samples toSamples(const Buffer& buffer, float gain)
{
    float peak = 0.f;
    for (const float v : buffer)
        peak = std::max(peak, std::abs(v));
    const float scale = peak > 0.f ? gain / peak : 0.f;
    Samples out(buffer.size());
    for (std::size_t i = 0; i < buffer.size(); ++i) {
        // Soft saturation keeps the loud parts round.
        const float v = std::tanh(buffer[i] * scale * 1.2f) / std::tanh(1.2f);
        out[i] = static_cast<std::int16_t>(std::clamp(v, -1.f, 1.f) * 32000.f);
    }
    return out;
}

/// Low thump with a falling pitch, the body of every mechanical hit.
void addThump(Buffer& buffer, std::size_t start, float fromHz, float toHz, float length, float gain)
{
    float phase = 0.f;
    for (std::size_t i = 0; i < frames(length) && start + i < buffer.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        const float hz = toHz + (fromHz - toHz) * decay(t, length * 0.25f);
        phase += Pi2 * hz / Rate;
        buffer[start + i] += gain * std::sin(phase) * decay(t, length * 0.3f) * std::min(1.f, t * 400.f);
    }
}

/// Inharmonic decaying partials: struck metal.
void addRing(Buffer& buffer, std::size_t start, float baseHz, float length, float gain)
{
    constexpr float ratios[] = {1.f, 1.47f, 2.09f, 2.56f};
    constexpr float levels[] = {1.f, 0.6f, 0.35f, 0.2f};
    for (std::size_t i = 0; i < frames(length) && start + i < buffer.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        float v = 0.f;
        for (int k = 0; k < 4; ++k)
            v += levels[k] * std::sin(Pi2 * baseHz * ratios[k] * t) * decay(t, length * 0.3f / (1.f + 0.5f * static_cast<float>(k)));
        buffer[start + i] += gain * v;
    }
}

/// Burst of filtered noise: the click of a latch.
void addClick(Buffer& buffer, std::size_t start, float length, float cutoff, float gain, Noise& noise)
{
    LowPass lp;
    for (std::size_t i = 0; i < frames(length) && start + i < buffer.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        const float n = noise();
        buffer[start + i] += gain * (n - lp.process(n, cutoff)) * decay(t, length * 0.25f);
    }
}
} // namespace

Samples chevronEngage()
{
    // Lasts as long as the engage animation (0.9 s): a dull metallic slide,
    // swelling while the chevron moves down and fading as it returns. Mostly
    // filtered noise with a low, quiet servo tone, so it does not sound like
    // a drill.
    const float length = 0.9f;
    Buffer b(frames(length), 0.f);
    Noise noise;
    Resonator bodyA, bodyB, bodyC;
    LowPass dull;
    float phase = 0.f;
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        const float p = t / length;
        const float motion = std::sin(p * std::numbers::pi_v<float>);
        const float hz = 300.f + 120.f * motion;
        phase += Pi2 * hz / Rate;
        const float servo = std::sin(phase) + 0.3f * std::sin(phase * 2.f);
        const float n = noise();
        const float slide = bodyA.process(n, 620.f + 120.f * motion, 12.f) * 3.f
                            + bodyB.process(n, 980.f, 15.f) * 2.f
                            + bodyC.process(n, 1450.f, 18.f) * 1.f;
        const float grain = 0.7f + 0.3f * std::sin(Pi2 * 31.f * t);
        b[i] = dull.process(slide * grain + servo * 0.12f, 1800.f) * motion * envelope(t, length, 0.03f, 0.08f);
    }
    // Dull tick of the mechanism starting.
    addClick(b, 0, 0.02f, 900.f, 0.5f, noise);
    fadeEdges(b);
    return toSamples(b, 0.45f);
}

Samples chevronLock()
{
    Buffer b(frames(0.5f), 0.f);
    Noise noise;
    // Sharp metallic "clac": a bright latch click, short high rings and a
    // small body, without the heavy low thump.
    addClick(b, 0, 0.012f, 3500.f, 1.2f, noise);
    addClick(b, frames(0.006f), 0.02f, 1800.f, 0.5f, noise);
    addRing(b, 0, 1150.f, 0.3f, 0.35f);
    addRing(b, 0, 530.f, 0.25f, 0.2f);
    addThump(b, 0, 240.f, 110.f, 0.1f, 0.45f);
    fadeEdges(b);
    return toSamples(b, 0.85f);
}

Samples ringStop()
{
    // Thin metal plate struck with a hammer: a low fundamental with the
    // inharmonic modes of a plate, slightly detuned pairs that beat, and a
    // brief pitch drop as the plate flexes under the blow.
    const float length = 1.6f;
    Buffer b(frames(length), 0.f);
    Noise noise;
    constexpr float ratios[] = {1.f, 1.59f, 2.14f, 2.65f, 3.16f, 3.65f};
    constexpr float levels[] = {1.f, 0.55f, 0.4f, 0.25f, 0.15f, 0.1f};
    constexpr float baseHz = 135.f;
    std::array<float, 6> phases{};
    std::array<float, 6> detuned{};
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        const float bend = 1.f + 0.04f * decay(t, 0.03f);
        float v = 0.f;
        for (std::size_t k = 0; k < phases.size(); ++k) {
            const float hz = baseHz * ratios[k] * bend;
            phases[k] += Pi2 * hz / Rate;
            detuned[k] += Pi2 * hz * 1.004f / Rate;
            const float life = length * 0.45f / (1.f + 0.6f * static_cast<float>(k));
            v += levels[k] * (std::sin(phases[k]) + 0.5f * std::sin(detuned[k])) * decay(t, life);
        }
        b[i] = v * std::min(1.f, t * 2000.f);
    }
    // The hammer itself: a short dull knock.
    addThump(b, 0, 180.f, 90.f, 0.08f, 0.6f);
    addClick(b, 0, 0.01f, 1200.f, 0.5f, noise);
    fadeEdges(b);
    return toSamples(b, 0.6f);
}

Samples chevronFail()
{
    Buffer b(frames(1.f), 0.f);
    Noise noise;
    addThump(b, 0, 110.f, 40.f, 0.4f, 0.8f);
    // Grinding while the lock slips back.
    LowPass lp;
    for (std::size_t i = frames(0.08f); i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        const float grit = lp.process(noise(), 500.f) * (0.6f + 0.4f * std::sin(Pi2 * 23.f * t));
        const float buzz = std::sin(Pi2 * 47.f * t + 2.f * std::sin(Pi2 * 3.f * t));
        b[i] += (grit * 2.f + buzz * 0.3f) * envelope(t, 1.f, 0.05f, 0.5f) * 0.6f;
    }
    addRing(b, frames(0.75f), 180.f, 0.25f, 0.2f);
    fadeEdges(b);
    return toSamples(b, 0.8f);
}

Samples ringRoll()
{
    const float length = 2.f;
    Buffer b(frames(length + 0.2f), 0.f);
    Noise noise;
    LowPass rumble, grit;
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        // Heavy rumble, gear teeth passing and metal scraping the track.
        const float low = rumble.process(noise(), 120.f) * 3.f;
        const float teeth = std::pow(std::abs(std::sin(Pi2 * 9.f * t)), 8.f) * std::sin(Pi2 * 90.f * t);
        const float scrape = grit.process(noise(), 2200.f) * (0.5f + 0.5f * std::sin(Pi2 * 1.5f * t));
        b[i] = low + teeth * 0.35f + scrape * 0.25f + 0.25f * std::sin(Pi2 * 55.f * t);
    }
    makeLoop(b, 0.2f);
    return toSamples(b, 0.55f);
}

Samples kawoosh()
{
    const float length = 2.4f;
    Buffer b(frames(length), 0.f);
    Noise noise;
    LowPass lp1, lp2;
    addThump(b, 0, 90.f, 30.f, 1.2f, 0.9f);
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        // The filter opens fast with the burst, then closes as it falls back.
        const float open = t < 0.25f ? t / 0.25f : decay(t - 0.25f, 0.6f);
        const float cutoff = 150.f + 4500.f * open;
        const float n = lp2.process(lp1.process(noise(), cutoff), cutoff);
        const float body = std::sin(Pi2 * (70.f - 20.f * t) * t) * 0.3f;
        b[i] += (n * 2.5f + body) * envelope(t, length, 0.02f, 1.2f);
    }
    fadeEdges(b);
    return toSamples(b, 0.95f);
}

Samples horizonHum()
{
    const float length = 4.f;
    Buffer b(frames(length + 0.5f), 0.f);
    Noise noise;
    LowPass shimmer, lp;
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        // Slow beating hum with a watery shimmer on top.
        const float hum = std::sin(Pi2 * 62.f * t) + 0.6f * std::sin(Pi2 * 62.7f * t)
                          + 0.4f * std::sin(Pi2 * 124.f * t + std::sin(Pi2 * 0.5f * t));
        const float water = lp.process(shimmer.process(noise(), 1800.f) - noise() * 0.1f, 900.f)
                            * (0.6f + 0.4f * std::sin(Pi2 * 0.7f * t));
        b[i] = hum * 0.5f + water * 2.f;
    }
    makeLoop(b, 0.5f);
    return toSamples(b, 0.45f);
}

Samples horizonClose()
{
    const float length = 1.3f;
    Buffer b(frames(length), 0.f);
    Noise noise;
    LowPass lp;
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        const float cutoff = 2500.f * decay(t, 0.35f) + 80.f;
        const float n = lp.process(noise(), cutoff);
        const float drop = std::sin(Pi2 * (120.f * decay(t, 0.5f) + 30.f) * t);
        b[i] = (n * 2.f + drop * 0.5f) * decay(t, 0.45f) * std::min(1.f, t * 50.f);
    }
    fadeEdges(b);
    return toSamples(b, 0.8f);
}

namespace {
constexpr float IrisTravel = 1.4f; // gate::Iris::MoveDuration

/// Blades sliding over each other for the whole travel, growing louder.
Buffer irisBlades()
{
    Buffer b(frames(IrisTravel), 0.f);
    Noise noise;
    LowPass hiss;
    Resonator metalA, metalB, metalC;
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        const float p = t / IrisTravel;
        const float n = noise();
        const float scrape = metalA.process(n, 1100.f + 200.f * p, 20.f) * 2.5f
                             + metalB.process(n, 1700.f, 25.f) * 2.f
                             + metalC.process(n, 2500.f - 300.f * p, 25.f) * 1.f;
        const float rattle = std::pow(std::abs(std::sin(Pi2 * 14.f * t)), 10.f);
        const float h = hiss.process(n, 1500.f);
        const float motor = std::sin(Pi2 * (85.f + 10.f * t) * t) * 0.25f;
        b[i] = (scrape * (0.5f + rattle) + h * 0.12f + motor) * (0.45f + 0.55f * p) * envelope(t, IrisTravel, 0.08f, 0.02f);
    }
    return b;
}
} // namespace

Samples irisClose()
{
    Buffer b = irisBlades();
    b.resize(frames(IrisTravel + 1.1f), 0.f);
    Noise noise;
    // The blades meet: heavy metallic clang.
    const std::size_t hit = frames(IrisTravel - 0.02f);
    addClick(b, hit, 0.02f, 1500.f, 1.f, noise);
    addThump(b, hit, 110.f, 45.f, 0.35f, 1.2f);
    addRing(b, hit, 170.f, 1.1f, 0.55f);
    addRing(b, hit, 480.f, 0.6f, 0.2f);
    fadeEdges(b);
    return toSamples(b, 0.8f);
}

Samples irisOpen()
{
    // The closing sound played backwards: the clang's ring swells up to the
    // moment the blades are stowed, after a short unlatching click.
    Buffer b = irisBlades();
    Buffer ring(frames(IrisTravel), 0.f);
    addRing(ring, 0, 170.f, 1.1f, 0.5f);
    addRing(ring, 0, 480.f, 0.6f, 0.15f);
    for (std::size_t i = 0; i < b.size(); ++i)
        b[i] += ring[i];
    std::ranges::reverse(b);
    b.resize(frames(IrisTravel + 0.4f), 0.f);
    Noise noise;
    addClick(b, 0, 0.015f, 1500.f, 0.7f, noise);
    // Soft stop as the blades reach their housing.
    const std::size_t stop = frames(IrisTravel - 0.01f);
    addThump(b, stop, 130.f, 60.f, 0.25f, 0.8f);
    addClick(b, stop, 0.02f, 1500.f, 0.4f, noise);
    fadeEdges(b);
    return toSamples(b, 0.75f);
}

Samples irisImpact()
{
    Buffer b(frames(0.7f), 0.f);
    Noise noise;
    addThump(b, 0, 180.f, 55.f, 0.35f, 1.f);
    addClick(b, 0, 0.03f, 600.f, 0.5f, noise);
    addRing(b, 0, 240.f, 0.6f, 0.15f);
    fadeEdges(b);
    return toSamples(b, 0.85f);
}

Samples alarm()
{
    // Klaxon rising then falling, about one cycle per second.
    const float length = 1.2f;
    Buffer b(frames(length), 0.f);
    float phase = 0.f;
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        const float sweep = t < 0.8f ? t / 0.8f : 1.f - (t - 0.8f) / 0.4f;
        phase += Pi2 * (420.f + 260.f * sweep) / Rate;
        // Odd harmonics: a horn-like square.
        float v = 0.f;
        for (int k = 1; k <= 9; k += 2)
            v += std::sin(phase * static_cast<float>(k)) / static_cast<float>(k);
        b[i] = v * envelope(t, length, 0.03f, 0.08f);
    }
    return toSamples(b, 0.22f);
}

Samples dhdKey()
{
    Buffer b(frames(0.25f), 0.f);
    Noise noise;
    addClick(b, 0, 0.02f, 2000.f, 0.4f, noise);
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        b[i] += (std::sin(Pi2 * 523.f * t) + 0.4f * std::sin(Pi2 * 784.f * t)) * decay(t, 0.07f) * 0.5f;
    }
    fadeEdges(b);
    return toSamples(b, 0.5f);
}

Samples breaker()
{
    Buffer b(frames(0.8f), 0.f);
    Noise noise;
    addClick(b, 0, 0.03f, 1500.f, 0.6f, noise);
    addThump(b, 0, 180.f, 45.f, 0.7f, 1.f);
    addRing(b, 0, 320.f, 0.4f, 0.2f);
    fadeEdges(b);
    return toSamples(b, 0.8f);
}

Samples generatorHum()
{
    // Whole number of cycles of every partial: loops without a crossfade.
    Buffer b(frames(2.f), 0.f);
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        b[i] = (std::sin(Pi2 * 90.f * t) + 0.5f * std::sin(Pi2 * 180.f * t) + 0.2f * std::sin(Pi2 * 455.f * t))
               * (0.85f + 0.15f * std::sin(Pi2 * 2.f * t));
    }
    return toSamples(b, 0.2f);
}

Samples errorBuzz()
{
    Buffer b(frames(0.35f), 0.f);
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / Rate;
        float v = 0.f;
        for (int k = 1; k <= 7; k += 2)
            v += std::sin(Pi2 * 140.f * static_cast<float>(k) * t) / static_cast<float>(k);
        b[i] = v * envelope(t, 0.35f, 0.01f, 0.08f);
    }
    return toSamples(b, 0.25f);
}

} // namespace sgc::audio::synth
