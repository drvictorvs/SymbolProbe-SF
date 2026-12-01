#include "SymbolProbe/Config.h"

#include <Windows.h>
#include <algorithm>
#include <charconv>
#include <fstream>
#include <string_view>

namespace
{
    std::string Trim(std::string value)
    {
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            return {};
        }
        const auto last = value.find_last_not_of(" \t\r\n");
        return value.substr(first, last - first + 1);
    }

    bool ParseBool(std::string value, bool fallback)
    {
        std::ranges::transform(value, value.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        if (value == "1" || value == "true" || value == "yes" || value == "on") {
            return true;
        }
        if (value == "0" || value == "false" || value == "no" || value == "off") {
            return false;
        }
        return fallback;
    }
}

namespace SymbolProbe
{
    Config Config::Load(const std::filesystem::path& path)
    {
        Config result;
        std::ifstream input(path);
        if (!input) {
            return result;
        }

        std::string line;
        while (std::getline(input, line)) {
            line = Trim(line);
            if (line.empty() || line.starts_with('#') || line.starts_with(';') || line.starts_with('[')) {
                continue;
            }
            const auto equals = line.find('=');
            if (equals == std::string::npos) {
                continue;
            }
            auto key = Trim(line.substr(0, equals));
            auto value = Trim(line.substr(equals + 1));
            if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
                value = value.substr(1, value.size() - 2);
            }

            if (key == "bEnableGetSpaceshipProbe") {
                result.enableGetSpaceshipProbe = ParseBool(value, result.enableGetSpaceshipProbe);
            } else if (key == "bCaptureMemory") {
                result.captureMemory = ParseBool(value, result.captureMemory);
            } else if (key == "bAbortOnRuntimeMismatch") {
                result.abortOnRuntimeMismatch = ParseBool(value, result.abortOnRuntimeMismatch);
            } else if (key == "bVerifyPrologue") {
                result.verifyPrologue = ParseBool(value, result.verifyPrologue);
            } else if (key == "sOutputDirectory") {
                result.outputDirectory = value;
            } else if (key == "sExperimentLabel") {
                result.experimentLabel = value;
            } else if (key == "iMaxSamples") {
                std::size_t parsed{};
                const auto* begin = value.data();
                const auto* end = begin + value.size();
                if (auto [ptr, ec] = std::from_chars(begin, end, parsed); ec == std::errc{} && ptr == end) {
                    result.maxSamples = std::clamp<std::size_t>(parsed, 1, 100000);
                }
            }
        }
        return result;
    }
}
