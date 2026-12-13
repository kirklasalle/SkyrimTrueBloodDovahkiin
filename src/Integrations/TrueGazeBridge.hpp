#pragma once

#include <atomic>
#include <cstdint>
#include <string>

namespace TrueBlood::Integrations
{
    enum class HcepCognitiveMode : std::uint8_t
    {
        Logic = 0,
        Affect = 1,
        Spirit = 2,
        Heart = 3,
        Think = 4
    };

#pragma pack(push, 1)
    struct TrueGazeTelemetry
    {
        std::uint32_t actorFormId{0};
        std::uint32_t targetFormId{0};
        float gazePitchDeg{0.0f};
        float gazeYawDeg{0.0f};
        float mutualGazeDurationSec{0.0f};
        HcepCognitiveMode activeMode{HcepCognitiveMode::Logic};
        std::uint8_t isMutualGaze{0};
        std::uint8_t isBlinking{0};
        std::uint8_t lodTier{0};
        std::uint8_t gazeRegion{0};
        std::uint8_t padding[3]{0, 0, 0};
    };
#pragma pack(pop)

    static_assert(sizeof(TrueGazeTelemetry) == 28u, "TrueGazeAPI ABI struct size mismatch");

    /// Optional runtime bridge to SkyrimTrueGaze (TrueGaze.dll).
    /// Zero link-time dependency: resolves exported C symbols dynamically if loaded.
    class TrueGazeBridge
    {
    public:
        static TrueGazeBridge& Get();

        void Initialize() noexcept;

        [[nodiscard]] bool IsDetected() const noexcept
        {
            return _detected.load(std::memory_order_acquire);
        }
        [[nodiscard]] std::uint32_t PackedVersion() const noexcept
        {
            return _packedVersion.load(std::memory_order_acquire);
        }
        [[nodiscard]] std::string VersionString() const;
        [[nodiscard]] bool IsHcepConnected() const noexcept;
        [[nodiscard]] bool TryGetActorGaze(std::uint32_t a_actorFormId,
                                           TrueGazeTelemetry& a_outTelemetry) const noexcept;
        void OverrideActorMode(std::uint32_t a_actorFormId,
                               HcepCognitiveMode a_mode,
                               float a_durationSec = 5.0f) const noexcept;

    private:
        TrueGazeBridge() = default;

        using GetVersionFn = std::uint32_t (*)() noexcept;
        using GetTelemetryStructSizeFn = std::uint32_t (*)() noexcept;
        using IsHcepConnectedFn = bool (*)() noexcept;
        using GetActorGazeFn = bool (*)(std::uint32_t, TrueGazeTelemetry*) noexcept;
        using OverrideActorModeFn = void (*)(std::uint32_t, HcepCognitiveMode, float) noexcept;

        std::atomic<bool> _detected{false};
        std::atomic<std::uint32_t> _packedVersion{0u};
        GetVersionFn _getVersion{nullptr};
        IsHcepConnectedFn _isHcepConnected{nullptr};
        GetActorGazeFn _getActorGaze{nullptr};
        OverrideActorModeFn _overrideActorMode{nullptr};
    };
} // namespace TrueBlood::Integrations
