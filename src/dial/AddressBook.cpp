#include "dial/AddressBook.hpp"

#include <algorithm>

namespace sgc::dial {

AddressBook::AddressBook()
    : m_entries(destinations())
{
}

std::optional<std::size_t> AddressBook::indexOf(const Address& address) const
{
    const auto it = std::ranges::find(m_entries, address, &Destination::address);
    if (it == m_entries.end())
        return std::nullopt;
    return static_cast<std::size_t>(it - m_entries.begin());
}

std::string AddressBook::check(const Destination& entry, std::optional<std::size_t> ignore) const
{
    if (entry.name.empty())
        return "Le nom de la destination est obligatoire";
    if (const AddressError error = validate(entry.address); error != AddressError::None)
        return describe(error);
    if (const auto existing = indexOf(entry.address); existing && existing != ignore)
        return "Cette adresse est déjà celle de " + m_entries[*existing].name;
    return {};
}

bool AddressBook::add(Destination entry)
{
    if (!check(entry).empty())
        return false;
    m_entries.push_back(std::move(entry));
    return true;
}

bool AddressBook::replace(std::size_t index, Destination entry)
{
    if (index >= m_entries.size() || !check(entry, index).empty())
        return false;
    m_entries[index] = std::move(entry);
    return true;
}

void AddressBook::remove(std::size_t index)
{
    if (index < m_entries.size())
        m_entries.erase(m_entries.begin() + static_cast<std::ptrdiff_t>(index));
}

} // namespace sgc::dial
