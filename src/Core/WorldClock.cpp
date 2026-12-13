#include "Core/WorldClock.hpp"

#include <algorithm>
#include <cmath>

namespace TrueBlood::Core
{
    void WorldClock::Reset(double a_startDay) noexcept
    {
        const double safeDay = std::max(0.0, a_startDay);
        _state = WorldClockState{
            .gameDaysPassed = safeDay,
            .helgenExitDay = safeDay,
            .nodeEnteredDay = safeDay,
            .restHoldUntilDay = safeDay,
            .initialized = (a_startDay > 0.0)
        };
    }

    void WorldClock::ImportState(const WorldClockState& a_state) noexcept
    {
        auto safeDay = [](double d) noexcept -> double {
            return (std::isfinite(d) && d >= 0.0) ? d : 0.0;
        };
        _state.gameDaysPassed = safeDay(a_state.gameDaysPassed);
        _state.helgenExitDay = safeDay(a_state.helgenExitDay);
        _state.nodeEnteredDay = safeDay(a_state.nodeEnteredDay);
        _state.restHoldUntilDay = safeDay(a_state.restHoldUntilDay);
        _state.initialized = a_state.initialized;
    }

    void WorldClock::MarkHelgenExited(double a_gameDaysPassed) noexcept
    {
        const double safeDay = std::max(_state.gameDaysPassed, std::max(0.0, a_gameDaysPassed));
        _state.gameDaysPassed = safeDay;
        _state.helgenExitDay = safeDay;
        _state.nodeEnteredDay = safeDay;
        _state.restHoldUntilDay = safeDay;
        _state.initialized = true;
    }

    void WorldClock::MarkNodeEntered(double a_gameDaysPassed) noexcept
    {
        const double safeDay = std::max(_state.gameDaysPassed, a_gameDaysPassed);
        _state.gameDaysPassed = safeDay;
        _state.nodeEnteredDay = safeDay;
    }

    void WorldClock::MarkNodeEnteredAt(double a_enteredDay) noexcept
    {
        if (!std::isfinite(a_enteredDay))
        {
            return;
        }
        _state.nodeEnteredDay = std::clamp(a_enteredDay, 0.0, _state.gameDaysPassed);
    }

    void WorldClock::ApplyRestHold(double a_holdDays, PacingMode a_pacingMode) noexcept
    {
        if (a_pacingMode == PacingMode::Strict || a_holdDays <= 0.0)
        {
            return;
        }
        _state.restHoldUntilDay = std::max(_state.restHoldUntilDay, _state.gameDaysPassed + a_holdDays);
    }

    void WorldClock::AdvanceByDays(double a_deltaDays) noexcept
    {
        if (!std::isfinite(a_deltaDays) || a_deltaDays <= 0.0)
        {
            return;
        }
        _state.gameDaysPassed += a_deltaDays;
        _state.initialized = true;
    }

    double WorldClock::SyncGameDays(double a_gameDaysPassed) noexcept
    {
        if (!std::isfinite(a_gameDaysPassed) || a_gameDaysPassed < 0.0)
        {
            return 0.0;
        }
        if (!_state.initialized)
        {
            _state.gameDaysPassed = a_gameDaysPassed;
            _state.helgenExitDay = a_gameDaysPassed;
            _state.nodeEnteredDay = a_gameDaysPassed;
            _state.restHoldUntilDay = a_gameDaysPassed;
            _state.initialized = true;
            return 0.0;
        }
        if (a_gameDaysPassed <= _state.gameDaysPassed)
        {
            return 0.0;
        }
        const double delta = a_gameDaysPassed - _state.gameDaysPassed;
        _state.gameDaysPassed = a_gameDaysPassed;
        return delta;
    }

    double WorldClock::DaysSinceHelgen() const noexcept
    {
        return std::max(0.0, _state.gameDaysPassed - _state.helgenExitDay);
    }

    double WorldClock::DaysAtCurrentNode() const noexcept
    {
        return std::max(0.0, _state.gameDaysPassed - _state.nodeEnteredDay);
    }

    bool WorldClock::IsHoldingAtActGate(PacingMode a_pacingMode) const noexcept
    {
        if (a_pacingMode == PacingMode::Strict)
        {
            return false;
        }
        return _state.gameDaysPassed < _state.restHoldUntilDay;
    }
} // namespace TrueBlood::Core
