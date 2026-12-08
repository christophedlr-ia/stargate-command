#pragma once

#include <filesystem>

namespace sgc {

/// Per-user data directory: $XDG_DATA_HOME (or ~/.local/share) on Linux,
/// %APPDATA% on Windows, followed by "stargate-command".
[[nodiscard]] std::filesystem::path dataDirectory();

} // namespace sgc
