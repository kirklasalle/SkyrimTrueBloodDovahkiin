#include "Core/CoSaveCodec.hpp"

#include <cmath>
#include <cstring>

namespace TrueBlood::Core
{
    namespace
    {
        constexpr std::uint32_t kMaxVecItems = 4096u;
        constexpr std::uint32_t kMaxStrLen = 65536u;

        template <typename EnumT>
        [[nodiscard]] bool TryDecodeEnum(std::uint8_t a_raw, std::uint8_t a_maxValid, EnumT& a_out) noexcept
        {
            if (a_raw > a_maxValid)
            {
                return false;
            }
            a_out = static_cast<EnumT>(a_raw);
            return true;
        }

        [[nodiscard]] bool IsFiniteNonNeg(double a_val) noexcept
        {
            return std::isfinite(a_val) && a_val >= 0.0;
        }

        class Writer
        {
        public:
            template <typename T>
            void WritePod(const T& a_val)
            {
                const auto* ptr = reinterpret_cast<const std::uint8_t*>(&a_val);
                _buf.insert(_buf.end(), ptr, ptr + sizeof(T));
            }

            void WriteBool(bool a_val)
            {
                const std::uint8_t b = a_val ? 1u : 0u;
                WritePod(b);
            }

            void WriteString(const std::string& a_str)
            {
                const auto len = static_cast<std::uint32_t>(
                    a_str.size() <= kMaxStrLen ? a_str.size() : kMaxStrLen);
                WritePod(len);
                _buf.insert(_buf.end(), a_str.data(), a_str.data() + len);
            }

            [[nodiscard]] std::vector<std::uint8_t> Take() { return std::move(_buf); }

        private:
            std::vector<std::uint8_t> _buf;
        };

        class Reader
        {
        public:
            explicit Reader(const std::vector<std::uint8_t>& a_buf) noexcept
                : _data(a_buf.data()), _size(a_buf.size())
            {
            }

            template <typename T>
            bool ReadPod(T& a_out) noexcept
            {
                if (_pos + sizeof(T) > _size)
                {
                    return false;
                }
                std::memcpy(&a_out, _data + _pos, sizeof(T));
                _pos += sizeof(T);
                return true;
            }

            bool ReadBool(bool& a_out) noexcept
            {
                std::uint8_t b = 0;
                if (!ReadPod(b))
                {
                    return false;
                }
                a_out = (b != 0u);
                return true;
            }

            bool ReadString(std::string& a_out) noexcept
            {
                std::uint32_t len = 0;
                if (!ReadPod(len) || len > kMaxStrLen || _pos + len > _size)
                {
                    return false;
                }
                a_out.assign(reinterpret_cast<const char*>(_data + _pos), len);
                _pos += len;
                return true;
            }

            [[nodiscard]] bool AtEnd() const noexcept { return _pos == _size; }

        private:
            const std::uint8_t* _data{nullptr};
            std::size_t _size{0};
            std::size_t _pos{0};
        };
    } // namespace

    std::vector<std::uint8_t> CoSaveCodec::EncodeCampaign(const PersistentState& a_state,
                                                          std::uint32_t a_version)
    {
        Writer w;
        w.WritePod(a_state.clock.gameDaysPassed);
        w.WritePod(a_state.clock.helgenExitDay);
        w.WritePod(a_state.clock.nodeEnteredDay);
        w.WritePod(a_state.clock.restHoldUntilDay);
        w.WriteBool(a_state.clock.initialized);

        w.WriteBool(a_state.helgenExited);
        w.WriteBool(a_state.watchtowerTriggered);
        w.WriteBool(a_state.watchtowerCompleted);
        w.WriteBool(a_state.whiterunGateUnlocked);
        w.WriteBool(a_state.greybeardThunderFired);
        w.WriteBool(a_state.civilWarGateLifted);
        w.WritePod(a_state.currentNodeIndex);
        w.WritePod(static_cast<std::uint8_t>(a_state.simulationTier));
        w.WritePod(a_state.dragonbornRefFormId);
        w.WritePod(a_state.mirmulnirRefFormId);
        w.WritePod(a_state.wordsSuppressedCount);
        w.WritePod(a_state.soulsRedirectedCount);

        w.WriteString(a_state.dragonborn.name);
        w.WritePod(a_state.dragonborn.level);
        w.WritePod(static_cast<std::uint8_t>(a_state.dragonborn.armorTier));
        w.WritePod(a_state.dragonborn.unlockedShoutsMask);
        w.WritePod(a_state.dragonborn.dragonSoulsStored);
        w.WritePod(a_state.dragonborn.honorScore);
        w.WritePod(a_state.dragonborn.ruthlessnessScore);
        w.WritePod(static_cast<std::uint8_t>(a_state.dragonborn.status));
        w.WritePod(a_state.dragonborn.convalescenceEndDay);
        w.WritePod(a_state.dragonborn.timesFallen);

        w.WritePod(a_state.alduinThreat.threatPercent);
        w.WritePod(a_state.alduinThreat.escalationEvents);
        w.WriteBool(a_state.alduinThreat.worldCrisisActive);
        w.WritePod(a_state.alduinThreat.ambushCadenceMultiplier);

        const auto keyCount = static_cast<std::uint32_t>(
            std::min<std::size_t>(a_state.clearedAftermathKeys.size(), kMaxVecItems));
        w.WritePod(keyCount);
        for (std::uint32_t i = 0; i < keyCount; ++i)
        {
            w.WriteString(a_state.clearedAftermathKeys[i]);
        }

        // v5: Climax outcome & applied dungeon aftermath cells
        w.WritePod(static_cast<std::uint8_t>(a_state.climaxOutcome));
        w.WriteBool(a_state.earnedSkuldafnPassage);
        w.WriteBool(a_state.legendEndingTriggered);
        w.WritePod(a_state.sovngardeVictoryDay);
        const auto cellCount = static_cast<std::uint32_t>(
            std::min<std::size_t>(a_state.appliedAftermathCellIds.size(), kMaxVecItems));
        w.WritePod(cellCount);
        for (std::uint32_t i = 0; i < cellCount; ++i)
        {
            w.WritePod(a_state.appliedAftermathCellIds[i]);
        }

        // v6: Mid-save adoption, baseline vanilla MQ snapshot & silenced Word Wall restoration list
        w.WritePod(static_cast<std::uint8_t>(a_state.adoptionKind));
        w.WriteBool(a_state.adoptedMidSave);
        w.WriteBool(a_state.preserveExistingPlayerShouts);
        w.WriteBool(a_state.uninstallPrepared);
        w.WritePod(a_state.baselineNodeIndex);

        const auto snapCount = static_cast<std::uint32_t>(
            std::min<std::size_t>(a_state.baselineVanillaQuests.size(), kMaxVecItems));
        w.WritePod(snapCount);
        for (std::uint32_t i = 0; i < snapCount; ++i)
        {
            const auto& q = a_state.baselineVanillaQuests[i];
            w.WritePod(q.formId);
            w.WritePod(q.stage);
            w.WriteBool(q.wasRunning);
            w.WriteBool(q.wasCompleted);
            w.WriteBool(q.wasEnabled);
        }

        const auto wallRefCount = static_cast<std::uint32_t>(
            std::min<std::size_t>(a_state.silencedWordWallRefIds.size(), kMaxVecItems));
        w.WritePod(wallRefCount);
        for (std::uint32_t i = 0; i < wallRefCount; ++i)
        {
            w.WritePod(a_state.silencedWordWallRefIds[i]);
        }

        // v7: Applied Dragonborn asymmetric scaled level (prevents permanent stat stacking on reload)
        if (a_version >= 7u)
        {
            w.WritePod(a_state.dragonborn.appliedScaledLevel);
        }

        // v8: Post-Watchtower grace timestamp & Dragonborn Agency / Economy state
        if (a_version >= 8u)
        {
            w.WritePod(a_state.watchtowerCompletedDay);
            w.WritePod(a_state.economy.goldSeptims);
            w.WritePod(a_state.economy.dragonBonesCollected);
            w.WritePod(a_state.economy.dragonScalesCollected);
            w.WritePod(a_state.economy.chestsLootedCount);
            w.WritePod(a_state.economy.potionsPurchased);
            w.WritePod(a_state.economy.gearUpgradesPurchased);
            w.WritePod(a_state.economy.innStaysPaid);
            w.WritePod(static_cast<std::uint8_t>(a_state.economy.activeGoal));
            w.WriteString(a_state.economy.activeGoalReason);
            w.WriteString(a_state.economy.activeSidequestTitle);
            w.WritePod(a_state.economy.activeSidequestUntilDay);
            const auto questItemCount = static_cast<std::uint32_t>(
                std::min<std::size_t>(a_state.economy.questItemsSecured.size(), 64u));
            w.WritePod(questItemCount);
            for (std::uint32_t i = 0; i < questItemCount; ++i)
            {
                w.WriteString(a_state.economy.questItemsSecured[i]);
            }
        }

        // v9: Circadian routine/hobbies, Guild Allegiance, Civil War Stance & Premier Sidequests
        if (a_version >= 9u)
        {
            w.WritePod(static_cast<std::uint8_t>(a_state.life.currentActivity));
            w.WritePod(a_state.life.lastGameHour);
            w.WritePod(a_state.life.mealsCooked);
            w.WritePod(a_state.life.mealsEaten);
            w.WritePod(a_state.life.potionsBrewed);
            w.WritePod(a_state.life.poisonsBrewed);
            w.WritePod(a_state.life.fishCaught);
            w.WritePod(a_state.life.gameHunted);
            w.WritePod(static_cast<std::uint8_t>(a_state.life.guildAllegiance));
            w.WritePod(static_cast<std::uint8_t>(a_state.life.civilWarStance));
            w.WritePod(a_state.life.warReadinessPercent);
            w.WriteBool(a_state.life.councilPrepComplete);
            w.WriteString(a_state.life.preferredRoutineOverride);
            const auto pqCount = static_cast<std::uint32_t>(
                std::min<std::size_t>(a_state.life.completedPremierSidequests.size(), 32u));
            w.WritePod(pqCount);
            for (std::uint32_t i = 0; i < pqCount; ++i)
            {
                w.WriteString(a_state.life.completedPremierSidequests[i]);
            }
        }

        // v10: Wilderness camping refs, milestone autosaves, diegetic sighting marker, and follower rewards
        if (a_version >= 10u)
        {
            w.WritePod(a_state.campFireRefFormId);
            w.WritePod(a_state.campBedrollRefFormId);
            w.WritePod(a_state.milestoneAutosaveMask);
            w.WriteString(a_state.lastKnownSighting.hold);
            w.WriteString(a_state.lastKnownSighting.source);
            w.WriteString(a_state.lastKnownSighting.label);
            w.WritePod(a_state.lastKnownSighting.gameDay);
            w.WritePod(a_state.lastKnownSighting.worldX);
            w.WritePod(a_state.lastKnownSighting.worldY);
            w.WritePod(a_state.lastKnownSighting.worldZ);
            w.WritePod(a_state.lastKnownSighting.markerRefFormId);
            w.WriteBool(a_state.lastKnownSighting.known);

            w.WritePod(a_state.followerRewards.playerServiceDays);
            w.WritePod(a_state.followerRewards.lastServiceAccrualDay);
            w.WritePod(a_state.followerRewards.claimedServiceMask);
            w.WritePod(a_state.followerRewards.claimedPlotMask);
            w.WritePod(a_state.followerRewards.lastNeedProvisionDay);
            w.WritePod(a_state.followerRewards.giftsGivenCount);
            const auto rwCount = static_cast<std::uint32_t>(
                std::min<std::size_t>(a_state.followerRewards.grantedRewardTitles.size(), 32u));
            w.WritePod(rwCount);
            for (std::uint32_t i = 0; i < rwCount; ++i)
            {
                w.WriteString(a_state.followerRewards.grantedRewardTitles[i]);
            }
        }
        return w.Take();
    }

    bool CoSaveCodec::DecodeCampaign(const std::vector<std::uint8_t>& a_bytes,
                                     PersistentState& a_state,
                                     std::uint32_t a_version) noexcept
    {
        try
        {
            if (a_bytes.empty() || a_bytes.size() > kMaxRecordBytes ||
                (a_version < 1u || a_version > kSerializationVersion))
            {
                return false;
            }
            PersistentState tmp = a_state;
            Reader r(a_bytes);
            std::uint8_t tierU8 = 0;
            std::uint8_t armorU8 = 0;
            std::uint8_t statusU8 = 0;
            std::uint32_t keyCount = 0;

            if (!r.ReadPod(tmp.clock.gameDaysPassed) ||
                !r.ReadPod(tmp.clock.helgenExitDay) ||
                !r.ReadPod(tmp.clock.nodeEnteredDay) ||
                !r.ReadPod(tmp.clock.restHoldUntilDay) ||
                !r.ReadBool(tmp.clock.initialized) ||
                !r.ReadBool(tmp.helgenExited) ||
                !r.ReadBool(tmp.watchtowerTriggered) ||
                !r.ReadBool(tmp.watchtowerCompleted) ||
                !r.ReadBool(tmp.whiterunGateUnlocked) ||
                !r.ReadBool(tmp.greybeardThunderFired) ||
                !r.ReadBool(tmp.civilWarGateLifted) ||
                !r.ReadPod(tmp.currentNodeIndex) ||
                !r.ReadPod(tierU8))
            {
                return false;
            }

            if (a_version >= 2u)
            {
                if (!r.ReadPod(tmp.dragonbornRefFormId))
                {
                    return false;
                }
            }
            else
            {
                tmp.dragonbornRefFormId = 0;
            }

            if (a_version >= 3u)
            {
                if (!r.ReadPod(tmp.mirmulnirRefFormId) ||
                    !r.ReadPod(tmp.wordsSuppressedCount) ||
                    !r.ReadPod(tmp.soulsRedirectedCount))
                {
                    return false;
                }
            }
            else
            {
                tmp.mirmulnirRefFormId = 0;
                tmp.wordsSuppressedCount = 0;
                tmp.soulsRedirectedCount = 0;
            }

            if (!r.ReadString(tmp.dragonborn.name) ||
                !r.ReadPod(tmp.dragonborn.level) ||
                !r.ReadPod(armorU8) ||
                !r.ReadPod(tmp.dragonborn.unlockedShoutsMask) ||
                !r.ReadPod(tmp.dragonborn.dragonSoulsStored) ||
                !r.ReadPod(tmp.dragonborn.honorScore) ||
                !r.ReadPod(tmp.dragonborn.ruthlessnessScore) ||
                !r.ReadPod(statusU8) ||
                !r.ReadPod(tmp.dragonborn.convalescenceEndDay) ||
                !r.ReadPod(tmp.dragonborn.timesFallen) ||
                !r.ReadPod(tmp.alduinThreat.threatPercent) ||
                !r.ReadPod(tmp.alduinThreat.escalationEvents) ||
                !r.ReadBool(tmp.alduinThreat.worldCrisisActive) ||
                !r.ReadPod(tmp.alduinThreat.ambushCadenceMultiplier) ||
                !r.ReadPod(keyCount) || keyCount > kMaxVecItems)
            {
                return false;
            }

            if (!IsFiniteNonNeg(tmp.clock.gameDaysPassed) ||
                !IsFiniteNonNeg(tmp.clock.helgenExitDay) ||
                !IsFiniteNonNeg(tmp.clock.nodeEnteredDay) ||
                !IsFiniteNonNeg(tmp.clock.restHoldUntilDay) ||
                !IsFiniteNonNeg(tmp.dragonborn.honorScore) ||
                !IsFiniteNonNeg(tmp.dragonborn.ruthlessnessScore) ||
                !IsFiniteNonNeg(tmp.dragonborn.convalescenceEndDay) ||
                !IsFiniteNonNeg(tmp.alduinThreat.threatPercent) ||
                !std::isfinite(tmp.alduinThreat.ambushCadenceMultiplier) ||
                tmp.alduinThreat.ambushCadenceMultiplier <= 0.0 ||
                !TryDecodeEnum(tierU8, static_cast<std::uint8_t>(SimulationTier::Micro), tmp.simulationTier) ||
                !TryDecodeEnum(armorU8, static_cast<std::uint8_t>(ArmorTier::Dragonbone), tmp.dragonborn.armorTier) ||
                !TryDecodeEnum(statusU8, static_cast<std::uint8_t>(DragonbornStatus::CampaignComplete), tmp.dragonborn.status))
            {
                return false;
            }

            tmp.clearedAftermathKeys.clear();
            tmp.clearedAftermathKeys.reserve(keyCount);
            for (std::uint32_t i = 0; i < keyCount; ++i)
            {
                std::string k;
                if (!r.ReadString(k))
                {
                    return false;
                }
                tmp.clearedAftermathKeys.push_back(std::move(k));
            }

            if (a_version >= 5u)
            {
                std::uint8_t climaxU8 = 0;
                std::uint32_t cellCount = 0;
                if (!r.ReadPod(climaxU8) ||
                    !r.ReadBool(tmp.earnedSkuldafnPassage) ||
                    !r.ReadBool(tmp.legendEndingTriggered) ||
                    !r.ReadPod(tmp.sovngardeVictoryDay) ||
                    !r.ReadPod(cellCount) || cellCount > kMaxVecItems)
                {
                    return false;
                }
                if (!TryDecodeEnum(climaxU8, static_cast<std::uint8_t>(ClimaxOutcome::LegendEnding), tmp.climaxOutcome) ||
                    !IsFiniteNonNeg(tmp.sovngardeVictoryDay))
                {
                    return false;
                }
                tmp.appliedAftermathCellIds.clear();
                tmp.appliedAftermathCellIds.reserve(cellCount);
                for (std::uint32_t i = 0; i < cellCount; ++i)
                {
                    std::uint32_t cid = 0;
                    if (!r.ReadPod(cid))
                    {
                        return false;
                    }
                    tmp.appliedAftermathCellIds.push_back(cid);
                }
            }
            else
            {
                tmp.climaxOutcome = ClimaxOutcome::Undecided;
                tmp.earnedSkuldafnPassage = false;
                tmp.legendEndingTriggered = false;
                tmp.sovngardeVictoryDay = 0.0;
                tmp.appliedAftermathCellIds.clear();
            }

            if (a_version >= 6u)
            {
                std::uint8_t adoptU8 = 0;
                std::uint32_t snapCount = 0;
                std::uint32_t wallRefCount = 0;
                if (!r.ReadPod(adoptU8) ||
                    !r.ReadBool(tmp.adoptedMidSave) ||
                    !r.ReadBool(tmp.preserveExistingPlayerShouts) ||
                    !r.ReadBool(tmp.uninstallPrepared) ||
                    !r.ReadPod(tmp.baselineNodeIndex) ||
                    !r.ReadPod(snapCount) || snapCount > kMaxVecItems)
                {
                    return false;
                }
                if (!TryDecodeEnum(adoptU8, static_cast<std::uint8_t>(SaveAdoptionKind::PostAlduinEpilogue), tmp.adoptionKind))
                {
                    return false;
                }
                tmp.baselineVanillaQuests.clear();
                tmp.baselineVanillaQuests.reserve(snapCount);
                for (std::uint32_t i = 0; i < snapCount; ++i)
                {
                    VanillaQuestSnapshot q{};
                    if (!r.ReadPod(q.formId) ||
                        !r.ReadPod(q.stage) ||
                        !r.ReadBool(q.wasRunning) ||
                        !r.ReadBool(q.wasCompleted) ||
                        !r.ReadBool(q.wasEnabled))
                    {
                        return false;
                    }
                    tmp.baselineVanillaQuests.push_back(q);
                }

                if (!r.ReadPod(wallRefCount) || wallRefCount > kMaxVecItems)
                {
                    return false;
                }
                tmp.silencedWordWallRefIds.clear();
                tmp.silencedWordWallRefIds.reserve(wallRefCount);
                for (std::uint32_t i = 0; i < wallRefCount; ++i)
                {
                    std::uint32_t wid = 0;
                    if (!r.ReadPod(wid))
                    {
                        return false;
                    }
                    tmp.silencedWordWallRefIds.push_back(wid);
                }
            }
            else
            {
                tmp.adoptionKind = SaveAdoptionKind::FreshNewGame;
                tmp.adoptedMidSave = false;
                tmp.preserveExistingPlayerShouts = false;
                tmp.uninstallPrepared = false;
                tmp.baselineNodeIndex = 0;
                tmp.baselineVanillaQuests.clear();
                tmp.silencedWordWallRefIds.clear();
            }

            if (a_version >= 7u)
            {
                if (!r.ReadPod(tmp.dragonborn.appliedScaledLevel))
                {
                    return false;
                }
            }
            else
            {
                tmp.dragonborn.appliedScaledLevel = tmp.dragonborn.level;
            }

            if (a_version >= 8u)
            {
                std::uint8_t goalU8 = 0;
                std::uint32_t questItemCount = 0;
                if (!r.ReadPod(tmp.watchtowerCompletedDay) ||
                    !r.ReadPod(tmp.economy.goldSeptims) ||
                    !r.ReadPod(tmp.economy.dragonBonesCollected) ||
                    !r.ReadPod(tmp.economy.dragonScalesCollected) ||
                    !r.ReadPod(tmp.economy.chestsLootedCount) ||
                    !r.ReadPod(tmp.economy.potionsPurchased) ||
                    !r.ReadPod(tmp.economy.gearUpgradesPurchased) ||
                    !r.ReadPod(tmp.economy.innStaysPaid) ||
                    !r.ReadPod(goalU8) ||
                    !r.ReadString(tmp.economy.activeGoalReason) ||
                    !r.ReadString(tmp.economy.activeSidequestTitle) ||
                    !r.ReadPod(tmp.economy.activeSidequestUntilDay) ||
                    !r.ReadPod(questItemCount) || questItemCount > 64u)
                {
                    return false;
                }
                if (!IsFiniteNonNeg(tmp.watchtowerCompletedDay) ||
                    !IsFiniteNonNeg(tmp.economy.activeSidequestUntilDay) ||
                    !TryDecodeEnum(goalU8, static_cast<std::uint8_t>(StrategicGoal::AssaultSkuldafn), tmp.economy.activeGoal))
                {
                    return false;
                }
                tmp.economy.questItemsSecured.clear();
                tmp.economy.questItemsSecured.reserve(questItemCount);
                for (std::uint32_t i = 0; i < questItemCount; ++i)
                {
                    std::string item;
                    if (!r.ReadString(item))
                    {
                        return false;
                    }
                    tmp.economy.questItemsSecured.push_back(std::move(item));
                }
            }
            else
            {
                tmp.watchtowerCompletedDay = 0.0;
                tmp.economy = DragonbornEconomyState{};
            }

            if (a_version >= 9u)
            {
                std::uint8_t actU8 = 0;
                std::uint8_t guildU8 = 0;
                std::uint8_t stanceU8 = 0;
                std::uint32_t pqCount = 0;
                if (!r.ReadPod(actU8) ||
                    !r.ReadPod(tmp.life.lastGameHour) ||
                    !r.ReadPod(tmp.life.mealsCooked) ||
                    !r.ReadPod(tmp.life.mealsEaten) ||
                    !r.ReadPod(tmp.life.potionsBrewed) ||
                    !r.ReadPod(tmp.life.poisonsBrewed) ||
                    !r.ReadPod(tmp.life.fishCaught) ||
                    !r.ReadPod(tmp.life.gameHunted) ||
                    !r.ReadPod(guildU8) ||
                    !r.ReadPod(stanceU8) ||
                    !r.ReadPod(tmp.life.warReadinessPercent) ||
                    !r.ReadBool(tmp.life.councilPrepComplete) ||
                    !r.ReadString(tmp.life.preferredRoutineOverride) ||
                    !r.ReadPod(pqCount) || pqCount > 32u)
                {
                    return false;
                }
                if (!IsFiniteNonNeg(tmp.life.lastGameHour) || tmp.life.lastGameHour > 24.0 ||
                    !IsFiniteNonNeg(tmp.life.warReadinessPercent) || tmp.life.warReadinessPercent > 100.0 ||
                    !TryDecodeEnum(actU8, static_cast<std::uint8_t>(DailyRoutineActivity::QuestingAndMarch), tmp.life.currentActivity) ||
                    !TryDecodeEnum(guildU8, static_cast<std::uint8_t>(GuildAllegiance::VigilantOfStendarr), tmp.life.guildAllegiance) ||
                    !TryDecodeEnum(stanceU8, static_cast<std::uint8_t>(CivilWarStance::Stormcloaks), tmp.life.civilWarStance))
                {
                    return false;
                }
                tmp.life.completedPremierSidequests.clear();
                tmp.life.completedPremierSidequests.reserve(pqCount);
                for (std::uint32_t i = 0; i < pqCount; ++i)
                {
                    std::string pqId;
                    if (!r.ReadString(pqId))
                    {
                        return false;
                    }
                    tmp.life.completedPremierSidequests.push_back(std::move(pqId));
                }
            }
            else
            {
                tmp.life = DragonbornLifeState{};
            }

            if (a_version >= 10u)
            {
                std::uint32_t rwCount = 0;
                if (!r.ReadPod(tmp.campFireRefFormId) ||
                    !r.ReadPod(tmp.campBedrollRefFormId) ||
                    !r.ReadPod(tmp.milestoneAutosaveMask) ||
                    !r.ReadString(tmp.lastKnownSighting.hold) ||
                    !r.ReadString(tmp.lastKnownSighting.source) ||
                    !r.ReadString(tmp.lastKnownSighting.label) ||
                    !r.ReadPod(tmp.lastKnownSighting.gameDay) ||
                    !r.ReadPod(tmp.lastKnownSighting.worldX) ||
                    !r.ReadPod(tmp.lastKnownSighting.worldY) ||
                    !r.ReadPod(tmp.lastKnownSighting.worldZ) ||
                    !r.ReadPod(tmp.lastKnownSighting.markerRefFormId) ||
                    !r.ReadBool(tmp.lastKnownSighting.known) ||
                    !r.ReadPod(tmp.followerRewards.playerServiceDays) ||
                    !r.ReadPod(tmp.followerRewards.lastServiceAccrualDay) ||
                    !r.ReadPod(tmp.followerRewards.claimedServiceMask) ||
                    !r.ReadPod(tmp.followerRewards.claimedPlotMask) ||
                    !r.ReadPod(tmp.followerRewards.lastNeedProvisionDay) ||
                    !r.ReadPod(tmp.followerRewards.giftsGivenCount) ||
                    !r.ReadPod(rwCount) || rwCount > 32u)
                {
                    return false;
                }
                if (!IsFiniteNonNeg(tmp.lastKnownSighting.gameDay) ||
                    !std::isfinite(tmp.lastKnownSighting.worldX) ||
                    !std::isfinite(tmp.lastKnownSighting.worldY) ||
                    !std::isfinite(tmp.lastKnownSighting.worldZ) ||
                    !IsFiniteNonNeg(tmp.followerRewards.playerServiceDays) ||
                    !IsFiniteNonNeg(tmp.followerRewards.lastServiceAccrualDay) ||
                    !std::isfinite(tmp.followerRewards.lastNeedProvisionDay))
                {
                    return false;
                }
                tmp.followerRewards.grantedRewardTitles.clear();
                tmp.followerRewards.grantedRewardTitles.reserve(rwCount);
                for (std::uint32_t i = 0; i < rwCount; ++i)
                {
                    std::string rwTitle;
                    if (!r.ReadString(rwTitle))
                    {
                        return false;
                    }
                    tmp.followerRewards.grantedRewardTitles.push_back(std::move(rwTitle));
                }
            }
            else
            {
                tmp.campFireRefFormId = 0u;
                tmp.campBedrollRefFormId = 0u;
                tmp.milestoneAutosaveMask = 0u;
                tmp.lastKnownSighting = LastKnownSightingState{};
                tmp.followerRewards = FollowerRewardState{};
            }

            if (!r.AtEnd())
            {
                return false;
            }
            a_state = std::move(tmp);
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    std::vector<std::uint8_t> CoSaveCodec::EncodeRoster(const PersistentState& a_state)
    {
        Writer w;
        w.WritePod(a_state.maxUnlockedSlots);
        for (const auto& s : a_state.slots)
        {
            w.WritePod(s.slotIndex);
            w.WriteBool(s.unlocked);
            w.WriteBool(s.occupied);
            w.WriteBool(s.isPlayer);
            w.WriteBool(s.alive);
            w.WritePod(s.actorFormId);
            w.WriteString(s.name);
            w.WritePod(static_cast<std::uint8_t>(s.role));
            w.WritePod(s.trust);
            w.WritePod(s.combatContribution);
            w.WritePod(s.injuriesSustained);
        }
        w.WritePod(a_state.telemetry.aerialDamageTaken);
        w.WritePod(a_state.telemetry.flankStaggers);
        w.WritePod(a_state.telemetry.potionsBurned);
        w.WritePod(a_state.telemetry.ambushCount);
        w.WritePod(a_state.telemetry.dragonsSlain);
        w.WritePod(a_state.telemetry.battlesSurvivedTogether);
        w.WritePod(a_state.playerWorthinessScore);
        w.WritePod(static_cast<std::uint8_t>(a_state.playerStanding));
        w.WritePod(a_state.playerFriendlyFireStrikes);
        w.WriteBool(a_state.playerBattleWitnessedWatchtower);
        w.WritePod(static_cast<std::uint8_t>(a_state.playerPreferredRole));
        w.WriteString(a_state.playerName);
        w.WritePod(a_state.playerLevel);
        const auto deadCount = static_cast<std::uint32_t>(
            std::min<std::size_t>(a_state.fallenNpcCandidates.size(), kMaxVecItems));
        w.WritePod(deadCount);
        for (std::uint32_t i = 0; i < deadCount; ++i)
        {
            w.WriteString(a_state.fallenNpcCandidates[i]);
        }
        return w.Take();
    }

    bool CoSaveCodec::DecodeRoster(const std::vector<std::uint8_t>& a_bytes,
                                   PersistentState& a_state,
                                   std::uint32_t a_version) noexcept
    {
        try
        {
            if (a_bytes.empty() || a_bytes.size() > kMaxRecordBytes ||
                (a_version < 1u || a_version > kSerializationVersion))
            {
                return false;
            }
            PersistentState tmp = a_state;
            Reader r(a_bytes);
            if (!r.ReadPod(tmp.maxUnlockedSlots) || tmp.maxUnlockedSlots > 4u)
            {
                return false;
            }
            for (auto& s : tmp.slots)
            {
                std::uint8_t roleU8 = 0;
                if (!r.ReadPod(s.slotIndex) ||
                    !r.ReadBool(s.unlocked) ||
                    !r.ReadBool(s.occupied) ||
                    !r.ReadBool(s.isPlayer) ||
                    !r.ReadBool(s.alive) ||
                    !r.ReadPod(s.actorFormId) ||
                    !r.ReadString(s.name) ||
                    !r.ReadPod(roleU8) ||
                    !r.ReadPod(s.trust) ||
                    !r.ReadPod(s.combatContribution) ||
                    !r.ReadPod(s.injuriesSustained))
                {
                    return false;
                }
                if (s.slotIndex >= 4u ||
                    !TryDecodeEnum(roleU8, static_cast<std::uint8_t>(FollowerRole::Scout), s.role) ||
                    !std::isfinite(s.trust) ||
                    !std::isfinite(s.combatContribution))
                {
                    return false;
                }
            }

            std::uint8_t standingU8 = 0;
            std::uint8_t prefRoleU8 = 0;
            if (!r.ReadPod(tmp.telemetry.aerialDamageTaken) ||
                !r.ReadPod(tmp.telemetry.flankStaggers) ||
                !r.ReadPod(tmp.telemetry.potionsBurned) ||
                !r.ReadPod(tmp.telemetry.ambushCount) ||
                !r.ReadPod(tmp.telemetry.dragonsSlain) ||
                !r.ReadPod(tmp.telemetry.battlesSurvivedTogether) ||
                !r.ReadPod(tmp.playerWorthinessScore) ||
                !r.ReadPod(standingU8) ||
                !r.ReadPod(tmp.playerFriendlyFireStrikes) ||
                !r.ReadBool(tmp.playerBattleWitnessedWatchtower) ||
                !r.ReadPod(prefRoleU8) ||
                !r.ReadString(tmp.playerName) ||
                !r.ReadPod(tmp.playerLevel))
            {
                return false;
            }
            if (!IsFiniteNonNeg(tmp.telemetry.aerialDamageTaken) ||
                !std::isfinite(tmp.playerWorthinessScore) ||
                !TryDecodeEnum(standingU8, static_cast<std::uint8_t>(StandingRank::Lieutenant), tmp.playerStanding) ||
                !TryDecodeEnum(prefRoleU8, static_cast<std::uint8_t>(FollowerRole::Scout), tmp.playerPreferredRole))
            {
                return false;
            }
            tmp.fallenNpcCandidates.clear();
            if (a_version >= 4u)
            {
                std::uint32_t deadCount = 0;
                if (!r.ReadPod(deadCount) || deadCount > kMaxVecItems)
                {
                    return false;
                }
                tmp.fallenNpcCandidates.reserve(deadCount);
                for (std::uint32_t i = 0; i < deadCount; ++i)
                {
                    std::string nm;
                    if (!r.ReadString(nm))
                    {
                        return false;
                    }
                    tmp.fallenNpcCandidates.push_back(std::move(nm));
                }
            }
            if (!r.AtEnd())
            {
                return false;
            }
            a_state = std::move(tmp);
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    std::vector<std::uint8_t> CoSaveCodec::EncodeMortality(const PersistentState& a_state)
    {
        Writer w;
        w.WritePod(static_cast<std::uint8_t>(a_state.playerHealthState));
        w.WritePod(a_state.playerBleedoutRemainingSec);
        w.WritePod(a_state.playerInjuryEndDay);
        w.WritePod(a_state.playerInjuryStacks);

        const auto fallenCount = static_cast<std::uint32_t>(
            std::min<std::size_t>(a_state.hallOfTheFallen.size(), kMaxVecItems));
        w.WritePod(fallenCount);
        for (std::uint32_t i = 0; i < fallenCount; ++i)
        {
            const auto& f = a_state.hallOfTheFallen[i];
            w.WriteString(f.characterName);
            w.WriteString(f.deathHold);
            w.WriteString(f.campaignNodeId);
            w.WritePod(f.diedOnDay);
            w.WritePod(f.levelAtDeath);
            w.WritePod(static_cast<std::uint8_t>(f.rankAtDeath));
        }
        return w.Take();
    }

    bool CoSaveCodec::DecodeMortality(const std::vector<std::uint8_t>& a_bytes,
                                      PersistentState& a_state) noexcept
    {
        try
        {
            if (a_bytes.empty() || a_bytes.size() > kMaxRecordBytes)
            {
                return false;
            }
            PersistentState tmp = a_state;
            Reader r(a_bytes);
            std::uint8_t healthU8 = 0;
            std::uint32_t fallenCount = 0;

            if (!r.ReadPod(healthU8) ||
                !r.ReadPod(tmp.playerBleedoutRemainingSec) ||
                !r.ReadPod(tmp.playerInjuryEndDay) ||
                !r.ReadPod(tmp.playerInjuryStacks) ||
                !r.ReadPod(fallenCount) || fallenCount > kMaxVecItems)
            {
                return false;
            }
            if (!TryDecodeEnum(healthU8, static_cast<std::uint8_t>(PlayerHealthState::Dead), tmp.playerHealthState) ||
                !IsFiniteNonNeg(tmp.playerBleedoutRemainingSec) ||
                !IsFiniteNonNeg(tmp.playerInjuryEndDay))
            {
                return false;
            }

            tmp.hallOfTheFallen.clear();
            tmp.hallOfTheFallen.reserve(fallenCount);
            for (std::uint32_t i = 0; i < fallenCount; ++i)
            {
                FallenCharacterRecord rec{};
                std::uint8_t rankU8 = 0;
                if (!r.ReadString(rec.characterName) ||
                    !r.ReadString(rec.deathHold) ||
                    !r.ReadString(rec.campaignNodeId) ||
                    !r.ReadPod(rec.diedOnDay) ||
                    !r.ReadPod(rec.levelAtDeath) ||
                    !r.ReadPod(rankU8))
                {
                    return false;
                }
                if (!IsFiniteNonNeg(rec.diedOnDay) ||
                    !TryDecodeEnum(rankU8, static_cast<std::uint8_t>(StandingRank::Lieutenant), rec.rankAtDeath))
                {
                    return false;
                }
                tmp.hallOfTheFallen.push_back(std::move(rec));
            }
            if (!r.AtEnd())
            {
                return false;
            }
            a_state = std::move(tmp);
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    std::vector<std::uint8_t> CoSaveCodec::EncodeIntel(const PersistentState& a_state)
    {
        Writer w;
        w.WritePod(a_state.broadsheetIssue);
        w.WriteString(a_state.latestBroadsheetText);

        const auto dragCount = static_cast<std::uint32_t>(
            std::min<std::size_t>(a_state.unclaimedDragons.size(), kMaxVecItems));
        w.WritePod(dragCount);
        for (std::uint32_t i = 0; i < dragCount; ++i)
        {
            const auto& d = a_state.unclaimedDragons[i];
            w.WriteString(d.locationHold);
            w.WriteString(d.dragonName);
            w.WritePod(d.slainDay);
            w.WriteBool(d.reportedToDragonborn);
            w.WriteBool(d.soulClaimed);
        }

        const auto wallCount = static_cast<std::uint32_t>(
            std::min<std::size_t>(a_state.wordWallSightings.size(), kMaxVecItems));
        w.WritePod(wallCount);
        for (std::uint32_t i = 0; i < wallCount; ++i)
        {
            const auto& wall = a_state.wordWallSightings[i];
            w.WriteString(wall.locationName);
            w.WriteString(wall.hold);
            w.WritePod(wall.discoveredDay);
            w.WriteBool(wall.reportedToDragonborn);
            w.WriteBool(wall.absorbedByDragonborn);
        }

        const auto ledCount = static_cast<std::uint32_t>(
            std::min<std::size_t>(a_state.trackersLedger.size(), kMaxVecItems));
        w.WritePod(ledCount);
        for (std::uint32_t i = 0; i < ledCount; ++i)
        {
            const auto& e = a_state.trackersLedger[i];
            w.WritePod(e.dayStamp);
            w.WriteString(e.hold);
            w.WriteString(e.source);
            w.WriteString(e.summary);
        }
        return w.Take();
    }

    bool CoSaveCodec::DecodeIntel(const std::vector<std::uint8_t>& a_bytes,
                                  PersistentState& a_state) noexcept
    {
        try
        {
            if (a_bytes.empty() || a_bytes.size() > kMaxRecordBytes)
            {
                return false;
            }
            PersistentState tmp = a_state;
            Reader r(a_bytes);
            std::uint32_t dragCount = 0;
            std::uint32_t wallCount = 0;
            std::uint32_t ledCount = 0;

            if (!r.ReadPod(tmp.broadsheetIssue) ||
                !r.ReadString(tmp.latestBroadsheetText) ||
                !r.ReadPod(dragCount) || dragCount > kMaxVecItems)
            {
                return false;
            }

            tmp.unclaimedDragons.clear();
            tmp.unclaimedDragons.reserve(dragCount);
            for (std::uint32_t i = 0; i < dragCount; ++i)
            {
                UnclaimedDragonRecord d{};
                if (!r.ReadString(d.locationHold) ||
                    !r.ReadString(d.dragonName) ||
                    !r.ReadPod(d.slainDay) ||
                    !r.ReadBool(d.reportedToDragonborn) ||
                    !r.ReadBool(d.soulClaimed) ||
                    !IsFiniteNonNeg(d.slainDay))
                {
                    return false;
                }
                tmp.unclaimedDragons.push_back(std::move(d));
            }

            if (!r.ReadPod(wallCount) || wallCount > kMaxVecItems)
            {
                return false;
            }
            tmp.wordWallSightings.clear();
            tmp.wordWallSightings.reserve(wallCount);
            for (std::uint32_t i = 0; i < wallCount; ++i)
            {
                WordWallSighting w{};
                if (!r.ReadString(w.locationName) ||
                    !r.ReadString(w.hold) ||
                    !r.ReadPod(w.discoveredDay) ||
                    !r.ReadBool(w.reportedToDragonborn) ||
                    !r.ReadBool(w.absorbedByDragonborn) ||
                    !IsFiniteNonNeg(w.discoveredDay))
                {
                    return false;
                }
                tmp.wordWallSightings.push_back(std::move(w));
            }

            if (!r.ReadPod(ledCount) || ledCount > kMaxVecItems)
            {
                return false;
            }
            tmp.trackersLedger.clear();
            tmp.trackersLedger.reserve(ledCount);
            for (std::uint32_t i = 0; i < ledCount; ++i)
            {
                LedgerEntry e{};
                if (!r.ReadPod(e.dayStamp) ||
                    !r.ReadString(e.hold) ||
                    !r.ReadString(e.source) ||
                    !r.ReadString(e.summary) ||
                    !IsFiniteNonNeg(e.dayStamp))
                {
                    return false;
                }
                tmp.trackersLedger.push_back(std::move(e));
            }

            if (!r.AtEnd())
            {
                return false;
            }
            a_state = std::move(tmp);
            return true;
        }
        catch (...)
        {
            return false;
        }
    }
} // namespace TrueBlood::Core
