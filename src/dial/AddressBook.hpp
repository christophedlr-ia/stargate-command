#pragma once

#include "dial/GateNetwork.hpp"

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace sgc::dial {

/// Editable list of known destinations, seeded with the gate network.
class AddressBook {
public:
    AddressBook();

    [[nodiscard]] const std::vector<Destination>& entries() const { return m_entries; }
    [[nodiscard]] std::size_t size() const { return m_entries.size(); }
    [[nodiscard]] const Destination& at(std::size_t index) const { return m_entries.at(index); }

    /// Index of the entry with this address, if any.
    [[nodiscard]] std::optional<std::size_t> indexOf(const Address& address) const;

    /// Checks an entry before adding it (or replacing entry `ignore`): valid
    /// address not already used by another entry. Returns an error
    /// message (UTF-8), empty when the entry is acceptable.
    [[nodiscard]] std::string check(const Destination& entry,
                                    std::optional<std::size_t> ignore = std::nullopt) const;

    /// File used to persist the book: $XDG_DATA_HOME (or ~/.local/share) on
    /// Linux, %APPDATA% on Windows, under "stargate-command".
    [[nodiscard]] static std::filesystem::path defaultPath();

    /// Replaces the entries with those of the file. Returns false, keeping the
    /// current entries, if the file does not exist or cannot be read.
    /// Invalid lines are skipped.
    bool load(const std::filesystem::path& path);
    bool save(const std::filesystem::path& path) const;

    /// An entry without designation is given one (see defaultDesignation()).
    /// Return false and leave the book unchanged when check() fails.
    bool add(Destination entry);
    bool replace(std::size_t index, Destination entry);
    void remove(std::size_t index);

private:
    /// Designation the computer gives to an address ("P3X-774" style): always
    /// the same for an address, unless another entry of `others` has it.
    [[nodiscard]] static std::string defaultDesignation(const Address& address,
                                                        const std::vector<Destination>& others);

    std::vector<Destination> m_entries;
};

} // namespace sgc::dial
