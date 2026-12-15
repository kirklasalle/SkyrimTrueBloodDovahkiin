#include "Core/DiegeticIntel.hpp"

#include <iomanip>
#include <sstream>

namespace TrueBlood::Core
{
    void DiegeticIntel::Reset()
    {
        _broadsheetIssue = 0;
        _latestBroadsheetText.clear();
        _unclaimedDragons.clear();
        _wordWallSightings.clear();
        _ledger.clear();
    }

    void DiegeticIntel::ImportFromState(const PersistentState& a_state)
    {
        _broadsheetIssue = a_state.broadsheetIssue;
        _latestBroadsheetText = a_state.latestBroadsheetText;
        _unclaimedDragons = a_state.unclaimedDragons;
        _wordWallSightings = a_state.wordWallSightings;
        _ledger = a_state.trackersLedger;
    }

    void DiegeticIntel::ExportToState(PersistentState& a_state) const
    {
        a_state.broadsheetIssue = _broadsheetIssue;
        a_state.latestBroadsheetText = _latestBroadsheetText;
        a_state.unclaimedDragons = _unclaimedDragons;
        a_state.wordWallSightings = _wordWallSightings;
        a_state.trackersLedger = _ledger;
    }

    void DiegeticIntel::RecordUnclaimedDragon(std::string_view a_hold,
                                              std::string_view a_dragonName,
                                              double a_day)
    {
        _unclaimedDragons.push_back(UnclaimedDragonRecord{
            .locationHold = std::string{a_hold},
            .dragonName = std::string{a_dragonName},
            .slainDay = a_day,
            .reportedToDragonborn = false,
            .soulClaimed = false
        });
        AppendLedgerEntry(a_day, a_hold, "Field Observation",
                          "Unclaimed dragon corpse sighted (" + std::string{a_dragonName} +
                              ") - awaiting the Dragonborn.");
    }

    void DiegeticIntel::RecordWordWallSighting(std::string_view a_location,
                                               std::string_view a_hold,
                                               double a_day)
    {
        for (const auto& existing : _wordWallSightings)
        {
            if (existing.locationName == a_location)
            {
                return;
            }
        }
        _wordWallSightings.push_back(WordWallSighting{
            .locationName = std::string{a_location},
            .hold = std::string{a_hold},
            .discoveredDay = a_day,
            .reportedToDragonborn = false,
            .absorbedByDragonborn = false
        });
        AppendLedgerEntry(a_day, a_hold, "Word Wall Scouting",
                          "Ancient glowing runes charted at " + std::string{a_location} + ".");
    }

    bool DiegeticIntel::ReportNextUnclaimedDragonToDragonborn(double a_day)
    {
        for (auto& rec : _unclaimedDragons)
        {
            if (!rec.reportedToDragonborn)
            {
                rec.reportedToDragonborn = true;
                rec.soulClaimed = true;
                AppendLedgerEntry(a_day, rec.locationHold, "Intel Report",
                                  "Guided Dragonborn to unclaimed corpse: " + rec.dragonName + ".");
                return true;
            }
        }
        return false;
    }

    bool DiegeticIntel::ReportNextWordWallToDragonborn(double a_day)
    {
        for (auto& wall : _wordWallSightings)
        {
            if (!wall.reportedToDragonborn)
            {
                wall.reportedToDragonborn = true;
                wall.absorbedByDragonborn = true;
                AppendLedgerEntry(a_day, wall.hold, "Word Wall Report",
                                  "Shared Word Wall coordinates at " + wall.locationName + ".");
                return true;
            }
        }
        return false;
    }

    void DiegeticIntel::AppendLedgerEntry(double a_day,
                                          std::string_view a_hold,
                                          std::string_view a_source,
                                          std::string_view a_summary)
    {
        if (_ledger.size() >= 128)
        {
            _ledger.erase(_ledger.begin());
        }
        _ledger.push_back(LedgerEntry{
            .dayStamp = a_day,
            .hold = std::string{a_hold},
            .source = std::string{a_source},
            .summary = std::string{a_summary}
        });
    }

    std::string DiegeticIntel::GenerateBroadsheet(double a_currentDay,
                                                    const CampaignNode& a_currentNode,
                                                    const DragonbornState& a_dragonborn,
                                                    const AlduinThreatState& a_alduinThreat,
                                                    std::uint8_t a_activeFollowers,
                                                    std::uint8_t a_maxUnlockedSlots,
                                                    FollowerRole a_priorityNeed,
                                                    bool a_watchtowerActive,
                                                    ClimaxOutcome a_climaxOutcome,
                                                    std::string_view a_goalSummary,
                                                    std::string_view a_lifeSummary)
    {
        ++_broadsheetIssue;
        std::ostringstream ss;
        ss << "THE DOVAHKIIN DISPATCH - ISSUE #" << _broadsheetIssue << "\n"
           << "Day " << std::fixed << std::setprecision(1) << a_currentDay << " | "
           << ToString(a_currentNode.act) << "\n\n";

        if (a_dragonborn.status == DragonbornStatus::CampaignComplete ||
            a_climaxOutcome != ClimaxOutcome::Undecided)
        {
            ss << "[VICTORY SPECIAL EDITION] Alduin the World-Eater has fallen in Sovngarde! "
               << a_dragonborn.name << " returned in triumph (" << ToString(a_climaxOutcome)
               << "). Skyrim's skies are quiet at last.\n\n";
        }
        else if (a_watchtowerActive)
        {
            ss << "[URGENT] Dragon sighted circling Whiterun's Western Watchtower! "
               << a_dragonborn.name << " is marching with Whiterun's guard.\n\n";
        }

        ss << "Last Verified Sighting: " << a_currentNode.id << " (" << a_currentNode.hold << ")\n"
           << "Hero Status: " << ToString(a_dragonborn.status)
           << " | Kit: " << ToString(a_dragonborn.armorTier) << "\n";

        if (a_maxUnlockedSlots == 0)
        {
            ss << "Company Roster: Lone Warrior (0/4 slots opened)\n";
        }
        else
        {
            ss << "Company Roster: " << static_cast<unsigned>(a_activeFollowers) << "/"
               << static_cast<unsigned>(a_maxUnlockedSlots) << " active (Hard Cap 4)\n";
            if (a_activeFollowers < a_maxUnlockedSlots)
            {
                ss << "Seeking Proven Blade: Role Priority: " << ToString(a_priorityNeed) << "\n";
            }
        }
        if (!a_goalSummary.empty())
        {
            ss << "Strategic Goal: " << a_goalSummary << "\n";
        }
        if (!a_lifeSummary.empty())
        {
            ss << "Daily Focus: " << a_lifeSummary << "\n";
        }

        if (a_alduinThreat.worldCrisisActive || a_alduinThreat.threatPercent > 0.0)
        {
            ss << "\n[ALDUIN THREAT] World Escalation at "
               << static_cast<int>(a_alduinThreat.threatPercent) << "%";
            if (a_alduinThreat.worldCrisisActive)
            {
                ss << " - WORLD CRISIS IMMINENT!";
            }
            ss << "\n";
        }

        _latestBroadsheetText = ss.str();
        return _latestBroadsheetText;
    }

    std::string DiegeticIntel::GenerateTavernRumor(std::string_view a_tavernHold,
                                                     double a_currentDay,
                                                     const CampaignNode& a_currentNode,
                                                     const DragonbornState& a_dragonborn,
                                                     std::uint8_t a_activeFollowers,
                                                     std::uint8_t a_maxUnlockedSlots,
                                                     FollowerRole a_priorityNeed,
                                                     ClimaxOutcome a_climaxOutcome) const
    {
        std::ostringstream ss;
        ss << "Caravan talk in " << a_tavernHold << " (Day " << std::fixed << std::setprecision(1)
           << a_currentDay << "): ";
        if (a_dragonborn.status == DragonbornStatus::CampaignComplete ||
            a_climaxOutcome != ClimaxOutcome::Undecided)
        {
            ss << "Bards in every hall are singing of " << a_dragonborn.name
               << "'s victory over Alduin in Sovngarde (" << ToString(a_climaxOutcome) << ")!";
        }
        else if (a_dragonborn.status == DragonbornStatus::WoundedConvalescing)
        {
            ss << a_dragonborn.name << " pulled back wounded into " << a_currentNode.hold
               << " and is mending at the hearth.";
        }
        else if (a_maxUnlockedSlots == 0)
        {
            ss << "Some stubborn Nord named " << a_dragonborn.name
               << " was spotted in " << a_currentNode.hold << " Hold near " << a_currentNode.id
               << " - refuses all company so far.";
        }
        else if (a_activeFollowers < a_maxUnlockedSlots)
        {
            ss << "Word says " << a_dragonborn.name << " was last seen near " << a_currentNode.id
               << " in " << a_currentNode.hold << ", short a dependable "
               << ToString(a_priorityNeed) << ".";
        }
        else
        {
            ss << a_dragonborn.name << " rides with a full shield-wall of "
               << static_cast<unsigned>(a_activeFollowers) << " through "
               << a_currentNode.hold << " toward " << a_currentNode.id << ".";
        }
        return ss.str();
    }

    std::pair<std::string, std::string> DiegeticIntel::FormatConciseRumorHudLines(
        const CampaignNode& a_currentNode,
        const DragonbornState& a_dragonborn,
        std::uint8_t a_activeFollowers,
        std::uint8_t a_maxUnlockedSlots,
        FollowerRole a_priorityNeed,
        ClimaxOutcome a_climaxOutcome) const
    {
        auto clampHud = [](std::string s) {
            if (s.size() > 88u)
            {
                s.resize(85u);
                s += "...";
            }
            return s;
        };

        std::string line1;
        std::string line2;

        if (a_dragonborn.status == DragonbornStatus::CampaignComplete ||
            a_climaxOutcome != ClimaxOutcome::Undecided)
        {
            line1 = "Rumor: " + a_dragonborn.name + " slew Alduin in Sovngarde (" +
                    std::string{ToString(a_climaxOutcome)} + ").";
            line2 = "Full ballad logged in your Tracker's Ledger.";
        }
        else if (a_dragonborn.status == DragonbornStatus::WoundedConvalescing)
        {
            line1 = "Rumor: " + a_dragonborn.name + " pulled back wounded into " +
                    a_currentNode.hold + " (" + a_currentNode.id + ").";
            line2 = "Mending at the hearth -- full details in Tracker's Ledger.";
        }
        else
        {
            line1 = "Rumor: " + a_dragonborn.name + " sighted near " +
                    a_currentNode.id + " (" + a_currentNode.hold + " Hold).";
            if (a_maxUnlockedSlots == 0u)
            {
                line2 = "Travel status: Lone Nord (0/4 slots) -- see Tracker's Ledger.";
            }
            else if (a_activeFollowers < a_maxUnlockedSlots)
            {
                line2 = "Company (" + std::to_string(a_activeFollowers) + "/" +
                        std::to_string(a_maxUnlockedSlots) + ") seeks a " +
                        std::string{ToString(a_priorityNeed)} + " -- see Tracker's Ledger.";
            }
            else
            {
                line2 = "Company rides full (" + std::to_string(a_activeFollowers) + "/" +
                        std::to_string(a_maxUnlockedSlots) +
                        ") -- challenge & intel in Tracker's Ledger.";
            }
        }

        return {clampHud(std::move(line1)), clampHud(std::move(line2))};
    }

    std::string DiegeticIntel::FormatTrackersLedger(
        const std::vector<FallenCharacterRecord>& a_fallen) const
    {
        std::ostringstream ss;
        ss << "=== TRACKER'S LEDGER ===\n";
        if (_ledger.empty())
        {
            ss << "No verified leads yet. Visit an inn or await The Dovahkiin Dispatch.\n";
        }
        else
        {
            for (const auto& entry : _ledger)
            {
                ss << "[Day " << std::fixed << std::setprecision(1) << entry.dayStamp << "] ("
                   << entry.hold << " | " << entry.source << ") " << entry.summary << "\n";
            }
        }

        if (!a_fallen.empty())
        {
            ss << "\n=== HALL OF THE FALLEN ===\n";
            for (const auto& f : a_fallen)
            {
                ss << "- " << f.characterName << " (Lv." << f.levelAtDeath << ", "
                   << ToString(f.rankAtDeath) << ") fell at " << f.campaignNodeId << " ("
                   << f.deathHold << ") on Day " << std::fixed << std::setprecision(1)
                   << f.diedOnDay << "\n";
            }
        }
        return ss.str();
    }

    namespace
    {
        [[nodiscard]] std::string ToBookMarkup(std::string_view a_plain)
        {
            std::string body;
            body.reserve(a_plain.size() + 64);
            for (const char ch : a_plain)
            {
                if (ch == '\r')
                {
                    continue;
                }
                if (ch == '\n')
                {
                    body += "\r\n";
                }
                else if (ch == '<')
                {
                    body += "(";
                }
                else if (ch == '>')
                {
                    body += ")";
                }
                else if (static_cast<unsigned char>(ch) < 128u)
                {
                    body += ch;
                }
                else if ((static_cast<unsigned char>(ch) & 0xC0u) != 0x80u)
                {
                    body += '-';
                }
            }
            return "<p align=\"left\">\r\n" + body + "\r\n</p>";
        }
    } // namespace

    std::string DiegeticIntel::FormatBroadsheetForBookMenu() const
    {
        if (_latestBroadsheetText.empty())
        {
            return ToBookMarkup(
                "THE DOVAHKIIN DISPATCH\n\nNo courier broadsheet issued yet. "
                "Await the first dispatch after escaping Helgen or check tavern rumors.");
        }
        return ToBookMarkup(_latestBroadsheetText);
    }

    std::string DiegeticIntel::FormatLedgerForBookMenu(
        const std::vector<FallenCharacterRecord>& a_fallen) const
    {
        return ToBookMarkup(FormatTrackersLedger(a_fallen));
    }
} // namespace TrueBlood::Core
