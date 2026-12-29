#pragma once

#include <aegis/config.hpp>
#include <aegis/layout.hpp>

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace demo {

struct DemoOptions {
    std::filesystem::path configDir = "config";
    aegis::Tab tab = aegis::Tab::Aim;
    int width = 1280;
    int height = 1024;
    bool sizeExplicit = false;
    std::optional<float> uiScale;
    std::string screenshotPath;
    bool help = false;
};

inline const char* UsageText() {
    return "Aegis ImGui Template demo\n"
           "\n"
           "Usage:\n"
           "  aegis_demo [options]\n"
           "\n"
           "Options:\n"
           "  --tab <aim|visuals|misc|config>   Initial tab (default aim)\n"
           "  --size <WxH>                      Client or snapshot size in pixels (default 1280x1024)\n"
           "                                    Minimum: ceil(360*uiScale) x ceil(560*uiScale)\n"
           "  --ui-scale <1.0..2.0>             Override UI scale (default: DPI based interactive, 1.0 snapshot)\n"
           "  --config-dir <path>               Preset directory (default config)\n"
           "  --screenshot <png>                Render an offscreen PNG of --size and exit\n"
           "  --help                            Show this help and exit\n";
}

namespace cli_detail {

inline bool ParsePositiveInt(std::string_view text, int* out) {
    if (text.empty() || out == nullptr) {
        return false;
    }
    long long value = 0;
    for (const char c : text) {
        if (c < '0' || c > '9') {
            return false;
        }
        value = value * 10 + (c - '0');
        if (value > 2147483647LL) {
            return false;
        }
    }
    if (value <= 0) {
        return false;
    }
    *out = static_cast<int>(value);
    return true;
}

inline bool ParseSize(std::string_view text, int* width, int* height) {
    const std::size_t separator = text.find('x');
    if (separator == std::string_view::npos || text.find('x', separator + 1) != std::string_view::npos) {
        return false;
    }
    return ParsePositiveInt(text.substr(0, separator), width) &&
           ParsePositiveInt(text.substr(separator + 1), height);
}

inline bool ParseScale(std::string_view text, float* out) {
    if (text.empty() || out == nullptr) {
        return false;
    }
    std::string copy(text);
    char* end = nullptr;
    const float value = std::strtof(copy.c_str(), &end);
    if (end == copy.c_str() || *end != '\0') {
        return false;
    }
    if (!std::isfinite(value) || value < 1.0f || value > 2.0f) {
        return false;
    }
    *out = value;
    return true;
}

} // namespace cli_detail

inline DemoOptions ParseArgs(const std::vector<std::string>& args, std::string* error) {
    DemoOptions options;
    if (error != nullptr) {
        error->clear();
    }
    const auto fail = [&](const std::string& message) {
        if (error != nullptr) {
            *error = message;
        }
        return options;
    };

    try {
        for (std::size_t i = 1; i < args.size(); ++i) {
            const std::string& raw = args[i];
            if (raw.empty() || raw[0] != '-' || raw.size() < 2 || raw[1] != '-') {
                return fail("Unexpected argument: " + raw);
            }
            std::string flag = raw;
            std::optional<std::string> inlineValue;
            const std::size_t equals = raw.find('=');
            if (equals != std::string::npos) {
                flag = raw.substr(0, equals);
                inlineValue = raw.substr(equals + 1);
            }
            if (flag == "--help") {
                options.help = true;
                continue;
            }

            const bool needsValue =
                flag == "--tab" || flag == "--size" || flag == "--ui-scale" || flag == "--config-dir" ||
                flag == "--screenshot";
            if (!needsValue) {
                return fail("Unknown option: " + flag);
            }

            std::string value;
            if (inlineValue.has_value()) {
                value = *inlineValue;
            } else {
                if (i + 1 >= args.size()) {
                    return fail("Missing value for " + flag);
                }
                value = args[++i];
            }
            if (value.empty()) {
                return fail("Missing value for " + flag);
            }

            if (flag == "--tab") {
                aegis::Tab tab = aegis::Tab::Aim;
                if (!aegis::ParseTabName(value, &tab)) {
                    return fail("Invalid --tab value: " + value);
                }
                options.tab = tab;
            } else if (flag == "--size") {
                int width = 0;
                int height = 0;
                if (!cli_detail::ParseSize(value, &width, &height)) {
                    return fail("Invalid --size value: " + value + " (expected WxH)");
                }
                options.width = width;
                options.height = height;
                options.sizeExplicit = true;
            } else if (flag == "--ui-scale") {
                float scale = 1.0f;
                if (!cli_detail::ParseScale(value, &scale)) {
                    return fail("Invalid --ui-scale value: " + value + " (expected 1.0 to 2.0)");
                }
                options.uiScale = scale;
            } else if (flag == "--config-dir") {
                options.configDir = std::filesystem::path(value);
            } else if (flag == "--screenshot") {
                options.screenshotPath = value;
            }
        }
    } catch (const std::exception& exception) {
        return fail(std::string("Could not parse arguments: ") + exception.what());
    } catch (...) {
        return fail("Could not parse arguments");
    }
    return options;
}

inline bool ValidateOptions(const DemoOptions& options, float resolvedScale, std::string* error) {
    const auto fail = [&](const std::string& message) {
        if (error != nullptr) {
            *error = message;
        }
        return false;
    };
    if (!std::isfinite(resolvedScale) || resolvedScale < 1.0f || resolvedScale > 2.0f) {
        return fail("UI scale must be between 1.0 and 2.0");
    }
    const int minimumWidth = static_cast<int>(std::ceil(360.0 * static_cast<double>(resolvedScale)));
    const int minimumHeight = static_cast<int>(std::ceil(560.0 * static_cast<double>(resolvedScale)));
    if (options.width < minimumWidth || options.width > 8192) {
        return fail("Width must be between " + std::to_string(minimumWidth) + " and 8192 pixels");
    }
    if (options.height < minimumHeight || options.height > 8192) {
        return fail("Height must be between " + std::to_string(minimumHeight) + " and 8192 pixels");
    }
    if (error != nullptr) {
        error->clear();
    }
    return true;
}

} // namespace demo
