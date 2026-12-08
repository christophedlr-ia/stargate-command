#include "core/TextUtil.hpp"

#include <cwctype>

namespace sgc {

namespace {

/// Base letters of the Latin-1 range U+00C0..U+00FF ('\0' when unchanged).
/// An array rather than a string_view: the embedded NULs must not end it.
constexpr char32_t Latin1Base[] =
    U"aaaaaaaceeeeiiiidnooooo\0ouuuuyts"  // U+00C0..U+00DF
    U"aaaaaaaceeeeiiiidnooooo\0ouuuuyty"; // U+00E0..U+00FF

char32_t fold(char32_t c)
{
    if (c >= U'A' && c <= U'Z')
        return c - U'A' + U'a';
    if (c >= 0xC0 && c <= 0xFF) {
        const char32_t base = Latin1Base[c - 0xC0];
        return base != U'\0' ? base : c;
    }
    if (c == U'Œ' || c == U'œ')
        return U'o'; // close enough for searching
    return static_cast<char32_t>(std::towlower(static_cast<std::wint_t>(c)));
}

} // namespace

std::u32string foldForSearch(const sf::String& text)
{
    std::u32string result;
    result.reserve(text.getSize());
    for (const char32_t c : text)
        result.push_back(fold(c));
    return result;
}

std::u32string foldForSearch(std::string_view utf8)
{
    return foldForSearch(sf::String::fromUtf8(utf8.begin(), utf8.end()));
}

bool containsFolded(std::string_view haystack, const std::u32string& needle)
{
    return foldForSearch(haystack).find(needle) != std::u32string::npos;
}

} // namespace sgc
