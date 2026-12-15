#pragma once

#include "Core/Types.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace TrueBlood::Core
{
    class DiegeticIntel
    {
    public:
        void Reset();
        void ImportFromState(const PersistentState& a_state);
        void ExportToState(PersistentState& a_state) const;

        void RecordUnclaimedDragon(std::string_view a_hold,
                                   std::string_view a_dragonName,
                                   double a_day);

        void RecordWordWallSighting(std::string_view a_location,
                                    std::string_view a_hold,
                                    double a_day);

        bool ReportNextUnclaimedDragonToDragonborn(double a_day);
        bool ReportNextWordWallToDragonborn(double a_day);

        void AppendLedgerEntry(double a_day,
                               std::string_view a_hold,
                               std::string_view a_source,
                               std::string_view a_summary);

        [[nodiscard]] std::string GenerateBroadsheet(
            double a_currentDay,
            const CampaignNode& a_currentNode,
            const DragonbornState& a_dragonborn,
            const AlduinThreatState& a_alduinThreat,
            std::uint8_t a_activeFollowers,
            std::uint8_t a_maxUnlockedSlots,
            FollowerRole a_priorityNeed,
            bool a_watchtowerActive,
            ClimaxOutcome a_climaxOutcome = ClimaxOutcome::Undecided,
            std::string_view a_goalSummary = {},
            std::string_view a_lifeSummary = {});

        [[nodiscard]] std::string GenerateTavernRumor(
            std::string_view a_tavernHold,
            double a_currentDay,
            const CampaignNode& a_currentNode,
            const DragonbornState& a_dragonborn,
            std::uint8_t a_activeFollowers,
            std::uint8_t a_maxUnlockedSlots,
            FollowerRole a_priorityNeed,
            ClimaxOutcome a_climaxOutcome = ClimaxOutcome::Undecided) const;

        [[nodiscard]] std::pair<std::string, std::string> FormatConciseRumorHudLines(
            const CampaignNode& a_currentNode,
            const DragonbornState& a_dragonborn,
            std::uint8_t a_activeFollowers,
            std::uint8_t a_maxUnlockedSlots,
            FollowerRole a_priorityNeed,
            ClimaxOutcome a_climaxOutcome = ClimaxOutcome::Undecided) const;

        [[nodiscard]] std::string FormatTrackersLedger(
            const std::vector<FallenCharacterRecord>& a_fallen) const;

        [[nodiscard]] std::string FormatBroadsheetForBookMenu() const;
        [[nodiscard]] std::string FormatLedgerForBookMenu(
            const std::vector<FallenCharacterRecord>& a_fallen) const;

        [[nodiscard]] std::uint32_t BroadsheetIssue() const noexcept { return _broadsheetIssue; }
        [[nodiscard]] const std::string& LatestBroadsheetText() const noexcept
        {
            return _latestBroadsheetText;
        }
        [[nodiscard]] const std::vector<UnclaimedDragonRecord>& UnclaimedDragons() const noexcept
        {
            return _unclaimedDragons;
        }
        [[nodiscard]] const std::vector<WordWallSighting>& WordWallSightings() const noexcept
        {
            return _wordWallSightings;
        }
        [[nodiscard]] const std::vector<LedgerEntry>& Ledger() const noexcept { return _ledger; }

    private:
        std::uint32_t _broadsheetIssue{0};
        std::string _latestBroadsheetText;
        std::vector<UnclaimedDragonRecord> _unclaimedDragons;
        std::vector<WordWallSighting> _wordWallSightings;
        std::vector<LedgerEntry> _ledger;
    };
} // namespace TrueBlood::Core
