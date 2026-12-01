#include "SymbolProbe/Config.h"
#include "SymbolProbe/GetSpaceshipProbe.h"
#include "SymbolProbe/Recorder.h"
#include "SymbolProbe/Types.h"

#include <RE/Starfield.h>
#include <SFSE/SFSE.h>
#include <Windows.h>
#include <filesystem>
#include <memory>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>

namespace
{
    void InitializeLogging()
    {
        auto path = SFSE::log::log_directory();
        if (!path) {
            return;
        }
        *path /= "StarfieldSymbolProbe.log";
        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
        auto logger = std::make_shared<spdlog::logger>("global log", std::move(sink));
        logger->set_level(spdlog::level::trace);
        logger->flush_on(spdlog::level::info);
        spdlog::set_default_logger(std::move(logger));
    }

    void OnMessage(SFSE::MessagingInterface::Message* message)
    {
        if (!message) {
            return;
        }
        spdlog::debug("SFSE message type {}", message->type);
    }
}

extern "C" int DLLEXPORT; constinit auto SFSEPlugin_Version = []() noexcept {
    SFSE::PluginVersionData data{};
    data.PluginVersion(1);
    data.PluginName("StarfieldSymbolProbe");
    data.AuthorName("drvictorvs");
    data.UsesAddressLibrary(true);
    data.HasNoStructUse(false);
    data.IsLayoutDependent(true);
    data.CompatibleVersions({ SFSE::RUNTIME_LATEST });
    return data;
}();

extern "C" int DLLEXPORT; bool SFSEAPI SFSEPlugin_Load(const SFSE::LoadInterface* sfse)
{
    SFSE::Init(sfse);
    InitializeLogging();
    spdlog::info("StarfieldSymbolProbe loading");

    // The loaded base may differ from the preferred PE image base because of
    // ASLR. REL::ID resolves against the loaded module, and all RVAs below are
    // calculated from the actual loaded base.
    const auto moduleBase = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    if (moduleBase == 0) {
        spdlog::error("Could not obtain Starfield.exe module base");
        return false;
    }
    spdlog::info("Starfield.exe loaded base 0x{:X}; preferred image base 0x{:X}",
        moduleBase, SymbolProbe::kPreferredImageBase);

    const auto configPath = std::filesystem::path{ R"(Data\SFSE\Plugins\StarfieldSymbolProbe.ini)" };
    const auto config = SymbolProbe::Config::Load(configPath);

    if (!SymbolProbe::Recorder::GetSingleton().Initialize(config, moduleBase)) {
        spdlog::error("Could not initialize evidence recorder");
        return false;
    }

    if (auto* messaging = SFSE::GetMessagingInterface()) {
        messaging->RegisterListener(OnMessage);
    }

    if (config.enableGetSpaceshipProbe) {
        // The probe replaces the verified handler pointer in the console/script
        // registration table. It does not patch executable instructions.
        if (!SymbolProbe::GetSpaceshipProbe::Install(config)) {
            spdlog::error("GetSpaceship probe requested but not installed");
            if (config.abortOnRuntimeMismatch) {
                return false;
            }
        }
    } else {
        spdlog::info("GetSpaceship probe disabled in INI; infrastructure-only mode");
    }

    spdlog::info("StarfieldSymbolProbe loaded");
    return true;
}
