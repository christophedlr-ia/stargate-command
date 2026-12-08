#include "dial/AddressBook.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <system_error>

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

namespace {
constexpr const char* FileHeader = "# stargate-command address book v1";
} // namespace

std::filesystem::path AddressBook::defaultPath()
{
    std::filesystem::path base;
#ifdef _WIN32
    if (const char* appData = std::getenv("APPDATA"))
        base = appData;
#else
    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg)
        base = xdg;
    else if (const char* home = std::getenv("HOME"))
        base = std::filesystem::path(home) / ".local" / "share";
#endif
    if (base.empty())
        base = ".";
    return base / "stargate-command" / "addresses.txt";
}

bool AddressBook::load(const std::filesystem::path& path)
{
    std::ifstream in(path);
    if (!in)
        return false;

    // One destination per line: name <TAB> designation <TAB> glyph indices.
    std::vector<Destination> entries;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line.front() == '#')
            continue;
        const auto tab1 = line.find('\t');
        const auto tab2 = tab1 == std::string::npos ? tab1 : line.find('\t', tab1 + 1);
        if (tab2 == std::string::npos)
            continue;

        Destination entry{line.substr(0, tab1), line.substr(tab1 + 1, tab2 - tab1 - 1), {}};
        std::istringstream glyphs(line.substr(tab2 + 1));
        for (int glyph = 0; glyphs >> glyph;)
            entry.address.push_back(glyph);

        const bool duplicate = std::ranges::find(entries, entry.address, &Destination::address) != entries.end();
        if (!entry.name.empty() && validate(entry.address) == AddressError::None && !duplicate)
            entries.push_back(std::move(entry));
    }
    m_entries = std::move(entries);
    return true;
}

bool AddressBook::save(const std::filesystem::path& path) const
{
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);

    // Write to a temporary file first so a failure never corrupts the book.
    const auto temporary = std::filesystem::path(path).concat(".tmp");
    {
        std::ofstream out(temporary, std::ios::trunc);
        if (!out)
            return false;
        out << FileHeader << '\n';
        for (const auto& entry : m_entries) {
            out << entry.name << '\t' << entry.designation << '\t';
            for (std::size_t i = 0; i < entry.address.size(); ++i)
                out << (i > 0 ? " " : "") << entry.address[i];
            out << '\n';
        }
        if (!out)
            return false;
    }
    std::filesystem::rename(temporary, path, ec);
    return !ec;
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
