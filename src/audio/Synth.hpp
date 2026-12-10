#pragma once

#include <cstdint>
#include <vector>

/// Procedural sound synthesis: every sound of the simulator is computed here,
/// as mono 16-bit samples.
namespace sgc::audio::synth {

inline constexpr unsigned SampleRate = 44100;

using Samples = std::vector<std::int16_t>;

[[nodiscard]] Samples chevronEngage(); // high metallic whine while the chevron moves
[[nodiscard]] Samples chevronLock();   // sharp metallic latch
[[nodiscard]] Samples chevronFail();   // clunk that slips and grinds
[[nodiscard]] Samples ringStop();      // "tung": hammer on a thin titanium plate
[[nodiscard]] Samples ringRoll();      // seamless loop: ring grinding on its track
[[nodiscard]] Samples kawoosh();       // event horizon burst
[[nodiscard]] Samples horizonHum();    // seamless loop: open wormhole
[[nodiscard]] Samples horizonClose();  // wormhole collapsing
[[nodiscard]] Samples irisClose();     // metallic blades sliding shut, final clang
[[nodiscard]] Samples irisOpen();      // the closing sound, roughly reversed
[[nodiscard]] Samples irisImpact();    // something hits the closed iris
[[nodiscard]] Samples alarm();         // seamless loop: unscheduled activation klaxon
[[nodiscard]] Samples dhdKey();        // DHD key press
[[nodiscard]] Samples breaker();       // heavy switch, power lost or back
[[nodiscard]] Samples generatorHum();  // seamless loop: naquadah generator
[[nodiscard]] Samples errorBuzz();     // rejected input

} // namespace sgc::audio::synth
