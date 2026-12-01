#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace SymbolProbe
{
    inline constexpr std::uint32_t kRuntimeMajor = 1;
    inline constexpr std::uint32_t kRuntimeMinor = 16;
    inline constexpr std::uint32_t kRuntimePatch = 244;
    inline constexpr std::uint32_t kRuntimeBuild = 0;
    inline constexpr std::uintptr_t kPreferredImageBase = 0x140000000ull;
    inline constexpr std::uint32_t kGetSpaceshipRegistrationSlotRVA = 0x8790BC8;
    inline constexpr std::uint64_t kGetSpaceshipAddressLibraryID = 173851;

    enum class Confidence : std::uint8_t
    {
        kStructural,
        kCandidate,
        kStrong,
        kConfirmed
    };

    struct MemorySample
    {
        std::uintptr_t address{};
        std::array<std::byte, 32> bytes{};
        std::uint8_t size{};
        bool readable{};
    };

    struct HandlerInvocation
    {
        std::uint64_t sequence{};
        std::uint64_t qpc{};
        std::uint32_t threadID{};
        std::uint32_t addressLibraryID{};
        std::uint32_t handlerRVA{};
        std::uintptr_t rcx{};
        std::uintptr_t rdx{};
        std::uintptr_t r8{};
        std::uintptr_t r9{};
        std::uintptr_t returnAddress{};
        MemorySample contextBefore{};
        MemorySample subjectBefore{};
        MemorySample resultBefore{};
        MemorySample resultAfter{};
    };
}
