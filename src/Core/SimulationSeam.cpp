#include "Core/SimulationSeam.hpp"

#include <cmath>

namespace TrueBlood::Core
{
    void SimulationSeamController::Reset(SimulationTier a_initialTier) noexcept
    {
        _currentTier = a_initialTier;
        _lastDecision = SeamDecision{};
        _lastDecision.tier = a_initialTier;
        _lastDecision.previousTier = a_initialTier;
        _telemetry = SeamTelemetry{};
    }

    SeamDecision SimulationSeamController::Evaluate(double a_playerDistanceToDragonborn,
                                                    bool a_playerHasLineOfSight,
                                                    DragonbornStatus a_status,
                                                    std::uint32_t a_currentNodeIndex,
                                                    std::uint32_t a_nextNodeIndex,
                                                    std::uint32_t a_currentLandmarkFormId,
                                                    std::uint32_t a_nextLandmarkFormId) noexcept
    {
        if (!std::isfinite(a_playerDistanceToDragonborn) || a_playerDistanceToDragonborn < 0.0)
        {
            a_playerDistanceToDragonborn = kMacroEnterDistance;
        }
        const SimulationTier prev = _currentTier;
        SimulationTier next = prev;

        // Hysteresis state machine:
        // - Must enter SeamHandoff between Macro and Micro (never jump directly across jitter).
        // - Distance < 4500 -> Micro (stepwise from Macro -> SeamHandoff first if approaching fast).
        // - Distance >= 6000 and !LOS -> Macro (stepwise from Micro -> SeamHandoff first if departing fast).
        // - [4500, 6000) or LOS while >= 4500 -> SeamHandoff (or stay in SeamHandoff).
        if (a_playerDistanceToDragonborn < kMicroEnterDistance)
        {
            next = (prev == SimulationTier::Macro) ? SimulationTier::SeamHandoff
                                                   : SimulationTier::Micro;
        }
        else if (a_playerDistanceToDragonborn >= kMacroEnterDistance && !a_playerHasLineOfSight)
        {
            next = (prev == SimulationTier::Micro) ? SimulationTier::SeamHandoff
                                                   : SimulationTier::Macro;
        }
        else
        {
            next = SimulationTier::SeamHandoff;
        }

        if (next != prev)
        {
            if (prev == SimulationTier::Macro && next == SimulationTier::SeamHandoff)
            {
                ++_telemetry.macroToSeamCount;
            }
            else if (prev == SimulationTier::SeamHandoff && next == SimulationTier::Micro)
            {
                ++_telemetry.seamToMicroCount;
            }
            else if (prev == SimulationTier::Micro && next == SimulationTier::SeamHandoff)
            {
                ++_telemetry.microToSeamCount;
            }
            else if (prev == SimulationTier::SeamHandoff && next == SimulationTier::Macro)
            {
                ++_telemetry.seamToMacroCount;
            }
        }

        _currentTier = next;

        const bool allowTeleport =
            (next == SimulationTier::Macro) &&
            !a_playerHasLineOfSight &&
            (a_playerDistanceToDragonborn >= kMacroEnterDistance);

        if (!allowTeleport && (a_playerDistanceToDragonborn >= kMicroEnterDistance || a_playerHasLineOfSight))
        {
            ++_telemetry.blockedTeleportCount;
        }

        _lastDecision.tier = next;
        _lastDecision.previousTier = prev;
        _lastDecision.tierChanged = (next != prev);
        _lastDecision.allowMacroTeleport = allowTeleport;

        return RefreshPackageIntent(a_status,
                                    a_currentNodeIndex,
                                    a_nextNodeIndex,
                                    a_currentLandmarkFormId,
                                    a_nextLandmarkFormId);
    }

    SeamDecision SimulationSeamController::RefreshPackageIntent(
        DragonbornStatus a_status,
        std::uint32_t a_currentNodeIndex,
        std::uint32_t a_nextNodeIndex,
        std::uint32_t a_currentLandmarkFormId,
        std::uint32_t a_nextLandmarkFormId) noexcept
    {
        PackageIntent pkg = PackageIntent::SandboxCurrent;
        std::uint32_t targetNode = a_currentNodeIndex;
        std::uint32_t targetLandmark = a_currentLandmarkFormId;

        if (a_status == DragonbornStatus::WoundedConvalescing)
        {
            pkg = PackageIntent::HoldPosition;
        }
        else if (a_status == DragonbornStatus::RestingAtHold)
        {
            pkg = PackageIntent::SandboxCurrent;
        }
        else if (a_status == DragonbornStatus::ActiveMarch &&
                 a_nextNodeIndex != a_currentNodeIndex &&
                 a_nextLandmarkFormId != 0)
        {
            pkg = PackageIntent::TravelToNode;
            targetNode = a_nextNodeIndex;
            targetLandmark = a_nextLandmarkFormId;
        }

        _lastDecision.desiredPackage = pkg;
        _lastDecision.targetNodeIndex = targetNode;
        _lastDecision.targetLandmarkFormId = targetLandmark;
        return _lastDecision;
    }
} // namespace TrueBlood::Core
