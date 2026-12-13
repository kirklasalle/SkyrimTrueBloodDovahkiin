#include "Integrations/TrueGazeBridge.hpp"

#include "PCH.h"

#include <Windows.h>
#include <cstdio>

namespace TrueBlood::Integrations
{
    TrueGazeBridge& TrueGazeBridge::Get()
    {
        static TrueGazeBridge instance;
        return instance;
    }

    void TrueGazeBridge::Initialize() noexcept
    {
        _detected.store(false, std::memory_order_relaxed);
        _packedVersion.store(0u, std::memory_order_relaxed);
        _getVersion = nullptr;
        _isHcepConnected = nullptr;
        _getActorGaze = nullptr;
        _overrideActorMode = nullptr;

        HMODULE mod = ::GetModuleHandleW(L"TrueGaze.dll");
        if (!mod)
        {
            logger::info("[TrueBlood::TrueGaze] TrueGaze.dll not loaded (standalone gaze mode).");
            return;
        }

        _getVersion = reinterpret_cast<GetVersionFn>(
            ::GetProcAddress(mod, "TrueGaze_GetVersion"));
        _isHcepConnected = reinterpret_cast<IsHcepConnectedFn>(
            ::GetProcAddress(mod, "TrueGaze_IsHcepConnected"));
        _getActorGaze = reinterpret_cast<GetActorGazeFn>(
            ::GetProcAddress(mod, "TrueGaze_GetActorGaze"));
        _overrideActorMode = reinterpret_cast<OverrideActorModeFn>(
            ::GetProcAddress(mod, "TrueGaze_OverrideActorMode"));

        if (_getVersion && _getActorGaze && _overrideActorMode)
        {
            const std::uint32_t ver = _getVersion();
            _packedVersion.store(ver, std::memory_order_relaxed);
            _detected.store(true, std::memory_order_relaxed);
            logger::info("[TrueBlood::TrueGaze] Detected TrueGaze.dll {} (HCEP={}) -- cognitive gaze cooperation active.",
                         VersionString(),
                         IsHcepConnected() ? "Connected" : "Offline");
        }
        else
        {
            logger::warn("[TrueBlood::TrueGaze] TrueGaze.dll found but expected C exports missing; cooperation disabled.");
        }
    }

    std::string TrueGazeBridge::VersionString() const
    {
        if (!_detected.load(std::memory_order_relaxed))
        {
            return "Not Installed";
        }
        const std::uint32_t v = _packedVersion.load(std::memory_order_relaxed);
        const unsigned major = (v >> 24) & 0xFFu;
        const unsigned minor = (v >> 16) & 0xFFu;
        const unsigned patch = (v >> 8) & 0xFFu;
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "v%u.%u.%u", major, minor, patch);
        return std::string{buf};
    }

    bool TrueGazeBridge::IsHcepConnected() const noexcept
    {
        if (!_detected.load(std::memory_order_relaxed) || !_isHcepConnected)
        {
            return false;
        }
        return _isHcepConnected();
    }

    bool TrueGazeBridge::TryGetActorGaze(std::uint32_t a_actorFormId,
                                         TrueGazeTelemetry& a_outTelemetry) const noexcept
    {
        if (!_detected.load(std::memory_order_relaxed) || !_getActorGaze || a_actorFormId == 0u)
        {
            return false;
        }
        return _getActorGaze(a_actorFormId, &a_outTelemetry);
    }

    void TrueGazeBridge::OverrideActorMode(std::uint32_t a_actorFormId,
                                           HcepCognitiveMode a_mode,
                                           float a_durationSec) const noexcept
    {
        if (!_detected.load(std::memory_order_relaxed) || !_overrideActorMode || a_actorFormId == 0u)
        {
            return;
        }
        _overrideActorMode(a_actorFormId, a_mode, a_durationSec);
    }
} // namespace TrueBlood::Integrations
