#pragma once

#include "Core/PartyRosterManager.hpp"
#include "Core/Types.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace TrueBlood::Core
{
    struct GoldSpendAction
    {
        bool executed{false};
        std::uint32_t goldSpent{0};
        std::uint32_t potionsToAdd{0};
        std::string purpose;
    };

    struct FollowerRewardGrant
    {
        std::string rewardId;
        std::string title;
        std::string hudMessage;
        std::uint32_t itemFormId{0u};
        std::uint32_t quantity{1u};
    };

    class DragonbornAgency
    {
    public:
        void Reset();
        void ImportFromState(const PersistentState& a_state);
        void ExportToState(PersistentState& a_state) const;

        void RecordLoot(std::uint32_t a_gold,
                        std::uint32_t a_bones,
                        std::uint32_t a_scales,
                        bool a_fromChest,
                        std::string_view a_questItemName = {});

        void SyncGoldCount(std::uint32_t a_liveGold) noexcept;

        GoldSpendAction EvaluateStrategy(double a_currentDay,
                                         const CampaignNode& a_node,
                                         const DragonbornState& a_dragonborn,
                                         const CombatTelemetry& a_telemetry,
                                         const PartyRosterManager& a_roster,
                                         const AlduinThreatState& a_threat);

        SidequestPollResult PollFollowersOnSidequest(std::string_view a_questTitle,
                                                     SidequestCategory a_category,
                                                     const PartyRosterManager& a_roster,
                                                     const AlduinThreatState& a_threat,
                                                     std::optional<bool> a_playerVote,
                                                     double a_currentDay);

        [[nodiscard]] const DragonbornEconomyState& State() const noexcept { return _state; }
        [[nodiscard]] const DragonbornLifeState& Life() const noexcept { return _life; }
        [[nodiscard]] static SidequestCategory InferSidequestCategory(std::string_view a_title) noexcept;

        [[nodiscard]] static const std::vector<PremierSidequest>& CanonicalPremierSidequests();

        [[nodiscard]] DailyRoutineActivity EvaluateDailyRoutine(
            double a_gameHour,
            double a_currentDay,
            const CampaignNode& a_node,
            const DragonbornState& a_dragonborn,
            const AlduinThreatState& a_threat,
            const RuntimeConfig& a_config);

        void RecordHabitOutcome(DailyRoutineActivity a_activity,
                                std::uint32_t a_potionsBrewed,
                                std::uint32_t a_poisonsBrewed,
                                std::uint32_t a_meals,
                                std::uint32_t a_fish,
                                std::uint32_t a_gameHunted);

        bool CompleteFinishedSidequestIfDue(double a_currentDay,
                                            std::string& a_outTitle,
                                            std::uint32_t& a_outRewardGold);

        [[nodiscard]] std::string SuggestNextPremierSidequest(const CampaignNode& a_node) const;

        void UpdateFactionAndWarPrep(const CampaignNode& a_node,
                                     const DragonbornState& a_dragonborn,
                                     const AlduinThreatState& a_threat,
                                     const RuntimeConfig& a_config,
                                     std::uint8_t a_activeFollowers);

        void SetGuildAllegiance(GuildAllegiance a_guild) noexcept { _life.guildAllegiance = a_guild; }
        void SetCivilWarStance(CivilWarStance a_stance) noexcept { _life.civilWarStance = a_stance; }
        void SetRoutineOverride(std::string_view a_override);

        [[nodiscard]] const FollowerRewardState& Rewards() const noexcept { return _rewards; }
        std::vector<FollowerRewardGrant> EvaluateFollowerRewards(
            double a_currentDay,
            std::size_t a_nodeIndex,
            const CampaignNode& a_node,
            bool a_watchtowerCompleted,
            bool a_climaxComplete,
            const PartyRosterManager& a_roster,
            const RuntimeConfig& a_config);
        [[nodiscard]] bool CanOfferNeedProvision(double a_currentDay) const noexcept;
        void RecordNeedProvision(double a_currentDay, std::string_view a_itemTitle);

    private:
        DragonbornEconomyState _state{};
        DragonbornLifeState _life{};
        FollowerRewardState _rewards{};
    };
} // namespace TrueBlood::Core
