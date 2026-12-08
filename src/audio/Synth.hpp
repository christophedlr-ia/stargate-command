#pragma once

#include <cstdint>
#include <vector>

/// Procedural sound synthesis: every sound of the simulator is computed here,
/// as mono 16-bit samples.
namespace sgc::audio::synth {

inline constexpr unsigned SampleRate = 44100;

using Samples = std::vector<std::int16_t>;

[[nodiscard]] Samples chevronLock();   // heavy clunk with metallic ring
[[nodiscard]] Samples chevronFail();   // clunk that slips and grinds
[[nodiscard]] Samples ringRoll();      // seamless loop: ring grinding on its track
[[nodiscard]] Samples kawoosh();       // event horizon burst
[[nodiscard]] Samples horizonHum();    // seamless loop: open wormhole
[[nodiscard]] Samples horizonClose();  // wormhole collapsing
[[nodiscard]] Samples irisMove();      // hydraulics and sliding blades
[[nodiscard]] Samples irisImpact();    // something hits the closed iris
[[nodiscard]] Samples alarm();         // seamless loop: unscheduled activation klaxon
[[nodiscard]] Samples dhdKey();        // DHD key press
[[nodiscard]] Samples errorBuzz();     // rejected input

} // namespace sgc::audio::synth
