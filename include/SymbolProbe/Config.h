#pragma once

#include <cstddef>
#include <filesystem>
#include <string>

namespace SymbolProbe
{
    struct Config
    {
        bool enableGetSpaceshipProbe{ false };
        bool captureMemory{ true };
        bool abortOnRuntimeMismatch{ true };
        bool verifyPrologue{ true };
        std::size_t maxSamples{ 2048 };
        std::filesystem::path outputDirectory{ R"(Data\SFSE\Plugins\StarfieldSymbolProbe)" };
        std::string experimentLabel{ "manual" };

        static Config Load(const std::filesystem::path& path);
    };
}
