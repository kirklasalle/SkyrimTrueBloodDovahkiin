#pragma once

#include "Core/Types.hpp"

namespace TrueBlood::Core
{
    class WorldClock
    {
    public:
        void Reset(double a_startDay = 0.0) noexcept;
        void ImportState(const WorldClockState& a_state) noexcept;
        [[nodiscard]] const WorldClockState& State() const noexcept { return _state; }

        void MarkHelgenExited(double a_gameDaysPassed) noexcept;
        void MarkNodeEntered(double a_gameDaysPassed) noexcept;
        void MarkNodeEnteredAt(double a_enteredDay) noexcept;
        void ApplyRestHold(double a_holdDays, PacingMode a_pacingMode) noexcept;
        void AdvanceByDays(double a_deltaDays) noexcept;

        /// Synchronizes with Skyrim's Calendar::GetDaysPassed(), rejecting backward/corrupt jumps.
        /// Returns positive elapsed days since previous sync.
        double SyncGameDays(double a_gameDaysPassed) noexcept;

        [[nodiscard]] double DaysSinceHelgen() const noexcept;
        [[nodiscard]] double DaysAtCurrentNode() const noexcept;
        [[nodiscard]] bool IsHoldingAtActGate(PacingMode a_pacingMode) const noexcept;

    private:
        WorldClockState _state{};
    };
} // namespace TrueBlood::Core
