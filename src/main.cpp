#include "core/Application.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <system_error>

namespace {

std::filesystem::path executablePath(const char* argv0)
{
    std::error_code ec;
#ifdef __linux__
    auto path = std::filesystem::canonical("/proc/self/exe", ec);
    if (!ec)
        return path;
#endif
    auto fallback = std::filesystem::absolute(argv0, ec);
    return ec ? std::filesystem::path(argv0) : fallback;
}

} // namespace

int main(int /*argc*/, char* argv[])
{
    try {
        sgc::Application app(executablePath(argv[0]));
        return app.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return 1;
    }
}
