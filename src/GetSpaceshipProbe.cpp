#include "SymbolProbe/GetSpaceshipProbe.h"

#include "SymbolProbe/Recorder.h"
#include "SymbolProbe/SafeMemory.h"
#include "SymbolProbe/Types.h"

#include <RE/Starfield.h>
#include <SFSE/SFSE.h>
#include <Windows.h>
#include <array>
#include <bit>
#include <cstring>
#include <intrin.h>
#include <spdlog/spdlog.h>

namespace
{
    using Handler = void (*)(void*, void*, void*, void*);

    // Verified from the user-supplied Starfield 1.16.244 disassembly at VA
    // 0x143420850. This is checked even though installation patches the
    // registration-table pointer rather than executable code.
    constexpr std::array<std::uint8_t, 13> kExpectedPrologue{
        0x48, 0x83, 0xEC, 0x48, 0x4D, 0x8B, 0x50, 0x10,
        0x48, 0x89, 0x54, 0x24, 0x20
    };

    bool WritePointerSafely(std::uintptr_t address, std::uintptr_t value) noexcept
    {
        DWORD oldProtect{};
        if (!VirtualProtect(reinterpret_cast<void*>(address), sizeof(value), PAGE_READWRITE, &oldProtect)) {
            return false;
        }
        auto* slot = reinterpret_cast<void* volatile*>(address);
        InterlockedExchangePointer(slot, reinterpret_cast<void*>(value));
        DWORD ignored{};
        const bool restored = VirtualProtect(reinterpret_cast<void*>(address), sizeof(value), oldProtect, &ignored) != FALSE;
        return restored;
    }

    struct Hook
    {
        static void Thunk(void* a1, void* context, void* subject, void* result)
        {
            auto& recorder = SymbolProbe::Recorder::GetSingleton();
            SymbolProbe::HandlerInvocation event{};
            event.sequence = recorder.NextSequence();
            LARGE_INTEGER counter{};
            QueryPerformanceCounter(&counter);
            event.qpc = static_cast<std::uint64_t>(counter.QuadPart);
            event.threadID = GetCurrentThreadId();
            event.addressLibraryID = static_cast<std::uint32_t>(SymbolProbe::kGetSpaceshipAddressLibraryID);

            const auto moduleBase = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
            event.handlerRVA = static_cast<std::uint32_t>(_targetAddress - moduleBase);
            event.rcx = reinterpret_cast<std::uintptr_t>(a1);
            event.rdx = reinterpret_cast<std::uintptr_t>(context);
            event.r8 = reinterpret_cast<std::uintptr_t>(subject);
            event.r9 = reinterpret_cast<std::uintptr_t>(result);
            event.returnAddress = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
            event.contextBefore = SymbolProbe::CaptureMemory(event.rdx, 32);
            event.subjectBefore = SymbolProbe::CaptureMemory(event.r8, 32);
            event.resultBefore = SymbolProbe::CaptureMemory(event.r9, 32);

            _original(a1, context, subject, result);

            event.resultAfter = SymbolProbe::CaptureMemory(event.r9, 32);
            recorder.Record(event);
        }

        static inline Handler _original{};
        static inline std::uintptr_t _targetAddress{};
    };
}

namespace SymbolProbe
{
    bool GetSpaceshipProbe::Install(const Config& config)
    {
        REL::Relocation<std::uintptr_t> target{ REL::ID(kGetSpaceshipAddressLibraryID) };
        const auto address = target.address();
        if (address == 0 || !IsReadableRange(reinterpret_cast<void*>(address), kExpectedPrologue.size())) {
            spdlog::error("GetSpaceship ID {} did not resolve to readable code", kGetSpaceshipAddressLibraryID);
            return false;
        }

        if (config.verifyPrologue && std::memcmp(reinterpret_cast<void*>(address),
                kExpectedPrologue.data(), kExpectedPrologue.size()) != 0) {
            spdlog::error("GetSpaceship prologue verification failed at 0x{:X}; hook skipped", address);
            return false;
        }

        const auto moduleBase = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
        const auto slotAddress = moduleBase + kGetSpaceshipRegistrationSlotRVA;
        if (!IsReadableRange(reinterpret_cast<void*>(slotAddress), sizeof(std::uintptr_t))) {
            spdlog::error("GetSpaceship registration slot 0x{:X} is unreadable", slotAddress);
            return false;
        }

        const auto registeredHandler = *reinterpret_cast<const std::uintptr_t*>(slotAddress);
        if (registeredHandler != address) {
            spdlog::error(
                "GetSpaceship registration slot mismatch: slot 0x{:X} contains 0x{:X}, expected 0x{:X}",
                slotAddress, registeredHandler, address);
            return false;
        }

        Hook::_original = reinterpret_cast<Handler>(registeredHandler);
        Hook::_targetAddress = address;
        if (!WritePointerSafely(slotAddress, reinterpret_cast<std::uintptr_t>(Hook::Thunk))) {
            spdlog::error("Could not write GetSpaceship registration slot at 0x{:X}", slotAddress);
            Hook::_original = nullptr;
            Hook::_targetAddress = 0;
            return false;
        }
        spdlog::info(
            "GetSpaceship probe installed through registration slot: ID {} handler 0x{:X} slot 0x{:X}",
            kGetSpaceshipAddressLibraryID, address, slotAddress);
        return true;
    }
}
