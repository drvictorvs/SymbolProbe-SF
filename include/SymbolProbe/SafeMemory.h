#pragma once

#include "SymbolProbe/Types.h"

#include <cstddef>
#include <cstdint>

namespace SymbolProbe
{
    bool IsReadableRange(const void* address, std::size_t size) noexcept;
    MemorySample CaptureMemory(std::uintptr_t address, std::size_t size) noexcept;
}
