#pragma once

#include "Core/Types.hpp"

#include <cstdint>

namespace TrueBlood::Core
{
    enum class PackageIntent : std::uint8_t
    {
        None = 0,
        TravelToNode = 1,
        HoldPosition = 2,
        SandboxCurrent = 3
    };

    [[nodiscard]] constexpr std::string_view ToString(PackageIntent a_intent) noexcept
    {
        switch (a_intent)
        {
        case PackageIntent::TravelToNode:
            return "TravelToNode";
        case PackageIntent::HoldPosition:
            return "HoldPosition";
        case PackageIntent::SandboxCurrent:
            return "SandboxCurrent";
        default:
            return "None";
        }
    }

    struct SeamDecision
    {
        SimulationTier tier{SimulationTier::Macro};
        SimulationTier previousTier{SimulationTier::Macro};
        bool tierChanged{false};
        bool allowMacroTeleport{false};
        PackageIntent desiredPackage{PackageIntent::None};
        std::uint32_t targetNodeIndex{0};
        std::uint32_t targetLandmarkFormId{0};
    };

    struct SeamTelemetry
    {
        std::uint32_t macroToSeamCount{0};
        std::uint32_t seamToMicroCount{0};
        std::uint32_t microToSeamCount{0};
        std::uint32_t seamToMacroCount{0};
        std::uint32_t blockedTeleportCount{0};
    };

    class SimulationSeamController
    {
    public:
        static constexpr double kMicroEnterDistance = 4500.0;
        static constexpr double kMacroEnterDistance = 6000.0;

        void Reset(SimulationTier a_initialTier = SimulationTier::Macro) noexcept;

        [[nodiscard]] SeamDecision Evaluate(double a_playerDistanceToDragonborn,
                                            bool a_playerHasLineOfSight,
                                            DragonbornStatus a_status,
                                            std::uint32_t a_currentNodeIndex,
                                            std::uint32_t a_nextNodeIndex,
                                            std::uint32_t a_currentLandmarkFormId,
                                            std::uint32_t a_nextLandmarkFormId) noexcept;

        [[nodiscard]] SeamDecision RefreshPackageIntent(
            DragonbornStatus a_status,
            std::uint32_t a_currentNodeIndex,
            std::uint32_t a_nextNodeIndex,
            std::uint32_t a_currentLandmarkFormId,
            std::uint32_t a_nextLandmarkFormId) noexcept;

        [[nodiscard]] SimulationTier CurrentTier() const noexcept { return _currentTier; }
        [[nodiscard]] const SeamDecision& LastDecision() const noexcept { return _lastDecision; }
        [[nodiscard]] const SeamTelemetry& Telemetry() const noexcept { return _telemetry; }

    private:
        SimulationTier _currentTier{SimulationTier::Macro};
        SeamDecision _lastDecision{};
        SeamTelemetry _telemetry{};
    };
} // namespace TrueBlood::Core
