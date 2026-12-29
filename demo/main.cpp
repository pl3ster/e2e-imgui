#include "app.hpp"

#include <windows.h>

#include <shellapi.h>

#include <string>
#include <vector>

namespace {

std::string WideToUtf8(const wchar_t* text) {
    if (text == nullptr) {
        return {};
    }
    const int length = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (length <= 1) {
        return {};
    }
    std::string out(static_cast<std::size_t>(length - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, out.data(), length, nullptr, nullptr);
    return out;
}

} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::string> args;
    if (argv != nullptr) {
        args.reserve(static_cast<std::size_t>(argc));
        for (int i = 0; i < argc; ++i) {
            args.push_back(WideToUtf8(argv[i]));
        }
        LocalFree(argv);
    }
    if (args.empty()) {
        args.emplace_back("aegis_demo");
    }
    return demo::Run(args);
}
