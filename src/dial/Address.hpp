#pragma once

#include <string>
#include <vector>

/// Gate addresses: sequences of glyph indices ending with the point of origin.
namespace sgc::dial {

using Address = std::vector<int>;

inline constexpr std::size_t MinAddressLength = 7;
inline constexpr std::size_t MaxAddressLength = 9;

enum class AddressError {
    None,
    InvalidGlyph,
    Duplicate,
    TooLong,
    AlreadyComplete, // a symbol was added after the point of origin
    TooShort,
    MissingOrigin,
    OriginNotLast,
    LocalAddress,
};

/// Checks whether `glyph` may be appended to an address being entered.
[[nodiscard]] AddressError checkAppend(const Address& address, int glyph);

/// Full validation of an address before dialing.
[[nodiscard]] AddressError validate(const Address& address);

/// True when the address ends with the point of origin (input finished).
[[nodiscard]] bool isComplete(const Address& address);

/// French explanation of an error (UTF-8).
[[nodiscard]] std::string describe(AddressError error);

/// Glyph names separated by dashes (UTF-8).
[[nodiscard]] std::string toString(const Address& address);

} // namespace sgc::dial
