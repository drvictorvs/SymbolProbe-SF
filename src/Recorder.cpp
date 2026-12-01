#include "SymbolProbe/Recorder.h"

#include <Windows.h>
#include <chrono>
#include <format>
#include <iomanip>
#include <sstream>

namespace SymbolProbe
{
    Recorder& Recorder::GetSingleton()
    {
        static Recorder singleton;
        return singleton;
    }

    bool Recorder::Initialize(const Config& config, std::uintptr_t moduleBase)
    {
        _config = config;
        _moduleBase = moduleBase;
        std::error_code ec;
        std::filesystem::create_directories(_config.outputDirectory, ec);
        if (ec) {
            return false;
        }

        const auto path = _config.outputDirectory / "observations.jsonl";
        _stream.open(path, std::ios::out | std::ios::app);
        if (!_stream) {
            return false;
        }
        _active.store(true, std::memory_order_release);
        _stream << std::format(
            "{{\"record\":\"session\",\"runtime\":\"1.16.244.0\",\"moduleBase\":\"0x{:X}\",\"label\":\"{}\"}}\n",
            _moduleBase, Escape(_config.experimentLabel));
        _stream.flush();
        return true;
    }

    std::uint64_t Recorder::NextSequence() noexcept
    {
        return _sequence.fetch_add(1, std::memory_order_relaxed) + 1;
    }

    bool Recorder::Active() const noexcept
    {
        return _active.load(std::memory_order_acquire);
    }

    void Recorder::Record(const HandlerInvocation& event) noexcept
    {
        if (!Active()) {
            return;
        }
        const auto index = _written.fetch_add(1, std::memory_order_relaxed);
        if (index >= _config.maxSamples) {
            _active.store(false, std::memory_order_release);
            return;
        }

        try {
            std::scoped_lock lock(_mutex);
            _stream << std::format(
                "{{\"record\":\"handler\",\"sequence\":{},\"qpc\":{},\"thread\":{},"
                "\"runtime\":\"1.16.244.0\",\"experiment\":\"{}\","
                "\"handler\":{{\"id\":{},\"rva\":\"0x{:X}\"}},"
                "\"registers\":{{\"rcx\":\"0x{:X}\",\"rdx\":\"0x{:X}\",\"r8\":\"0x{:X}\",\"r9\":\"0x{:X}\",\"return\":\"0x{:X}\"}},"
                "\"before\":{{\"context\":{},\"subject\":{},\"result\":{}}},"
                "\"after\":{{\"result\":{}}}}}\n",
                event.sequence, event.qpc, event.threadID, Escape(_config.experimentLabel),
                event.addressLibraryID, event.handlerRVA,
                event.rcx, event.rdx, event.r8, event.r9, event.returnAddress,
                EncodeSample(event.contextBefore), EncodeSample(event.subjectBefore),
                EncodeSample(event.resultBefore), EncodeSample(event.resultAfter));
            _stream.flush();
        } catch (...) {
            _active.store(false, std::memory_order_release);
        }
    }

    std::string Recorder::EncodeSample(const MemorySample& sample) const
    {
        std::ostringstream bytes;
        bytes << std::hex << std::uppercase << std::setfill('0');
        if (sample.readable) {
            for (std::size_t i = 0; i < sample.size; ++i) {
                bytes << std::setw(2) << std::to_integer<unsigned int>(sample.bytes[i]);
            }
        }
        return std::format("{{\"address\":\"0x{:X}\",\"readable\":{},\"size\":{},\"hex\":\"{}\"}}",
            sample.address, sample.readable ? "true" : "false", sample.size, bytes.str());
    }

    std::string Recorder::Escape(std::string_view value) const
    {
        std::string result;
        result.reserve(value.size());
        for (const char ch : value) {
            switch (ch) {
            case '\\': result += "\\\\"; break;
            case '"': result += "\\\""; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default: result += ch; break;
            }
        }
        return result;
    }

    void Recorder::Shutdown() noexcept
    {
        _active.store(false, std::memory_order_release);
        try {
            std::scoped_lock lock(_mutex);
            if (_stream) {
                _stream.flush();
                _stream.close();
            }
        } catch (...) {}
    }
}
