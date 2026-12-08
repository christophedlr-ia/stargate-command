#pragma once

#include <SFML/System/String.hpp>

#include <string>
#include <string_view>

namespace sgc {

/// Lower-case form without accents, for case and accent insensitive search
/// ("Destinée" and "DESTINEE" both give "destinee").
[[nodiscard]] std::u32string foldForSearch(const sf::String& text);
[[nodiscard]] std::u32string foldForSearch(std::string_view utf8);

/// True when `needle` (already folded) appears in the folded `haystack`.
[[nodiscard]] bool containsFolded(std::string_view haystack, const std::u32string& needle);

} // namespace sgc
