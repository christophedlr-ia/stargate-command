#include "dial/Address.hpp"

#include "dial/GateNetwork.hpp"
#include "gate/Glyphs.hpp"

#include <algorithm>

namespace sgc::dial {

AddressError checkAppend(const Address& address, int glyph)
{
    if (glyph < 0 || glyph >= gate::GlyphCount)
        return AddressError::InvalidGlyph;
    if (isComplete(address))
        return AddressError::AlreadyComplete;
    if (std::ranges::find(address, glyph) != address.end())
        return AddressError::Duplicate;
    if (address.size() >= MaxAddressLength)
        return AddressError::TooLong;
    // The point of origin closes the address, so it needs enough symbols before it.
    if (glyph == gate::PointOfOrigin && address.size() + 1 < MinAddressLength)
        return AddressError::TooShort;
    if (glyph != gate::PointOfOrigin && address.size() + 1 >= MaxAddressLength)
        return AddressError::MissingOrigin;
    return AddressError::None;
}

AddressError validate(const Address& address)
{
    for (std::size_t i = 0; i < address.size(); ++i) {
        const int glyph = address[i];
        if (glyph < 0 || glyph >= gate::GlyphCount)
            return AddressError::InvalidGlyph;
        if (std::find(address.begin() + static_cast<std::ptrdiff_t>(i) + 1, address.end(), glyph)
            != address.end())
            return AddressError::Duplicate;
        if (glyph == gate::PointOfOrigin && i + 1 != address.size())
            return AddressError::OriginNotLast;
    }
    if (address.size() > MaxAddressLength)
        return AddressError::TooLong;
    if (!isComplete(address))
        return AddressError::MissingOrigin;
    if (address.size() < MinAddressLength)
        return AddressError::TooShort;
    if (address == localAddress())
        return AddressError::LocalAddress;
    return AddressError::None;
}

bool isComplete(const Address& address)
{
    return !address.empty() && address.back() == gate::PointOfOrigin;
}

std::string describe(AddressError error)
{
    switch (error) {
    case AddressError::None:
        return "Adresse valide";
    case AddressError::InvalidGlyph:
        return "Symbole inconnu";
    case AddressError::Duplicate:
        return "Un symbole ne peut apparaître qu'une fois dans une adresse";
    case AddressError::TooLong:
        return "Une adresse compte au plus 9 symboles";
    case AddressError::AlreadyComplete:
        return "Adresse terminée par le point d'origine : effacer pour la modifier";
    case AddressError::TooShort:
        return "Une adresse compte au moins 7 symboles, point d'origine compris";
    case AddressError::MissingOrigin:
        return "L'adresse doit se terminer par le point d'origine";
    case AddressError::OriginNotLast:
        return "Le point d'origine doit être le dernier symbole";
    case AddressError::LocalAddress:
        return "Impossible de composer l'adresse de cette porte";
    }
    return {};
}

std::string toString(const Address& address)
{
    std::string text;
    for (std::size_t i = 0; i < address.size(); ++i) {
        if (i > 0)
            text += " - ";
        text += gate::glyphName(address[i]);
    }
    return text;
}

} // namespace sgc::dial
