#include "dial/GateNetwork.hpp"

#include <algorithm>

namespace sgc::dial {

const Address& localAddress()
{
    // Taureau, Tête du Serpent, Capricorne, Licorne, Sagittaire, Orion, point d'origine.
    static const Address local{26, 6, 14, 31, 11, 29, 0};
    return local;
}

const std::vector<Destination>& destinations()
{
    static const std::vector<Destination> list{
        {"Abydos", "P2X-555", {16, 5, 15, 9, 36, 25, 0}},
        {"Chulak", "P3X-403", {22, 29, 16, 15, 4, 26, 0}},
        {"Dakara", "P5C-353", {19, 11, 3, 26, 7, 15, 0}},
        {"Tollana", "P3X-562", {21, 22, 17, 4, 3, 13, 0}},
        {"Langara", "P2C-257", {29, 14, 33, 15, 35, 8, 0}},
        {"Cimmeria", "P3X-984", {33, 19, 21, 7, 31, 16, 0}},
        {"Edora", "P5C-768", {3, 13, 9, 38, 1, 27, 0}},
        {"Heliopolis", "P8X-412", {4, 17, 1, 31, 24, 37, 0}},
        {"Kheb", "P4X-347", {37, 25, 1, 28, 38, 13, 0}},
        {"Orban", "P2X-338", {12, 15, 34, 22, 27, 17, 0}},
        {"Vagon Brei", "P3X-439", {2, 8, 31, 20, 10, 33, 0}},
        {"Argos", "P3X-8596", {24, 25, 32, 23, 21, 8, 0}},
        {"Juna", "P3X-866", {18, 30, 8, 10, 24, 19, 0}},
        {"Euronda", "P3X-367", {23, 34, 2, 19, 12, 9, 0}},
        {"Atlantis", "Pégase", {6, 26, 7, 22, 32, 31, 8, 0}},
        {"Destinée", "Vaisseau", {15, 7, 24, 5, 14, 23, 26, 35, 0}},
    };
    return list;
}

const Destination* findDestination(const Address& address)
{
    const auto& list = destinations();
    const auto it = std::ranges::find(list, address, &Destination::address);
    return it != list.end() ? &*it : nullptr;
}

} // namespace sgc::dial
