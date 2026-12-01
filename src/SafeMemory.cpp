#include "SymbolProbe/SafeMemory.h"

#include <Windows.h>
#include <algorithm>
#include <cstring>

namespace SymbolProbe
{
    bool IsReadableRange(const void* address, std::size_t size) noexcept
    {
        if (!address || size == 0) {
            return false;
        }

        MEMORY_BASIC_INFORMATION info{};
        if (VirtualQuery(address, &info, sizeof(info)) != sizeof(info)) {
            return false;
        }
        if (info.State != MEM_COMMIT || (info.Protect & PAGE_GUARD) != 0 || info.Protect == PAGE_NOACCESS) {
            return false;
        }
        constexpr DWORD readable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
                                   PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
        if ((info.Protect & readable) == 0) {
            return false;
        }

        const auto start = reinterpret_cast<std::uintptr_t>(address);
        const auto regionStart = reinterpret_cast<std::uintptr_t>(info.BaseAddress);
        const auto regionEnd = regionStart + info.RegionSize;
        return start >= regionStart && size <= regionEnd - start;
    }

    MemorySample CaptureMemory(std::uintptr_t address, std::size_t size) noexcept
    {
        MemorySample sample;
        sample.address = address;
        sample.size = static_cast<std::uint8_t>(std::min(size, sample.bytes.size()));
        sample.readable = IsReadableRange(reinterpret_cast<void*>(address), sample.size);
        if (sample.readable) {
            std::memcpy(sample.bytes.data(), reinterpret_cast<void*>(address), sample.size);
        }
        return sample;
    }
}
