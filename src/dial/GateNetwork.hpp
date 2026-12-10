#pragma once

#include "dial/Address.hpp"

#include <string>
#include <vector>

/// Known gates of the network. Provisional static data until the address book
/// (feature F3) makes it editable and persistent.
namespace sgc::dial {

struct Destination {
    std::string name;
    std::string designation;
    Address address;

    /// Given name, or the designation assigned by the computer.
    [[nodiscard]] const std::string& displayName() const { return name.empty() ? designation : name; }
};

/// Address of the local gate, which cannot be dialed.
[[nodiscard]] const Address& localAddress();

[[nodiscard]] const std::vector<Destination>& destinations();

/// Gate reachable at `address`, or nullptr if no gate answers.
[[nodiscard]] const Destination* findDestination(const Address& address);

} // namespace sgc::dial
