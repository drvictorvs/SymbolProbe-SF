#pragma once

#include "SymbolProbe/Config.h"
#include "SymbolProbe/Types.h"

#include <atomic>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>

namespace SymbolProbe
{
    class Recorder
    {
    public:
        static Recorder& GetSingleton();
        bool Initialize(const Config& config, std::uintptr_t moduleBase);
        void Record(const HandlerInvocation& event) noexcept;
        void Shutdown() noexcept;
        [[nodiscard]] std::uint64_t NextSequence() noexcept;
        [[nodiscard]] bool Active() const noexcept;

    private:
        std::string EncodeSample(const MemorySample& sample) const;
        std::string Escape(std::string_view value) const;

        Config _config{};
        std::uintptr_t _moduleBase{};
        std::ofstream _stream{};
        std::mutex _mutex{};
        std::atomic<std::uint64_t> _sequence{ 0 };
        std::atomic<std::size_t> _written{ 0 };
        std::atomic_bool _active{ false };
    };
}
