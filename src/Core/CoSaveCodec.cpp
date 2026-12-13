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

    std::vector<std::uint8_t> CoSaveCodec::EncodeCampaign(const PersistentState& a_state)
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
        return w.Take();
    }

    bool CoSaveCodec::DecodeCampaign(const std::vector<std::uint8_t>& a_bytes,
                                     PersistentState& a_state,
                                     std::uint32_t a_version) noexcept
    {
        if (a_bytes.empty() || a_bytes.size() > kMaxRecordBytes ||
            (a_version < 1u || a_version > 6u))
        {
            return false;
        }
        Reader r(a_bytes);
        std::uint8_t tierU8 = 0;
        std::uint8_t armorU8 = 0;
        std::uint8_t statusU8 = 0;
        std::uint32_t keyCount = 0;

        if (!r.ReadPod(a_state.clock.gameDaysPassed) ||
            !r.ReadPod(a_state.clock.helgenExitDay) ||
            !r.ReadPod(a_state.clock.nodeEnteredDay) ||
            !r.ReadPod(a_state.clock.restHoldUntilDay) ||
            !r.ReadBool(a_state.clock.initialized) ||
            !r.ReadBool(a_state.helgenExited) ||
            !r.ReadBool(a_state.watchtowerTriggered) ||
            !r.ReadBool(a_state.watchtowerCompleted) ||
            !r.ReadBool(a_state.whiterunGateUnlocked) ||
            !r.ReadBool(a_state.greybeardThunderFired) ||
            !r.ReadBool(a_state.civilWarGateLifted) ||
            !r.ReadPod(a_state.currentNodeIndex) ||
            !r.ReadPod(tierU8))
        {
            return false;
        }

        if (a_version >= 2u)
        {
            if (!r.ReadPod(a_state.dragonbornRefFormId))
            {
                return false;
            }
        }
        else
        {
            a_state.dragonbornRefFormId = 0;
        }

        if (a_version >= 3u)
        {
            if (!r.ReadPod(a_state.mirmulnirRefFormId) ||
                !r.ReadPod(a_state.wordsSuppressedCount) ||
                !r.ReadPod(a_state.soulsRedirectedCount))
            {
                return false;
            }
        }
        else
        {
            a_state.mirmulnirRefFormId = 0;
            a_state.wordsSuppressedCount = 0;
            a_state.soulsRedirectedCount = 0;
        }

        if (!r.ReadString(a_state.dragonborn.name) ||
            !r.ReadPod(a_state.dragonborn.level) ||
            !r.ReadPod(armorU8) ||
            !r.ReadPod(a_state.dragonborn.unlockedShoutsMask) ||
            !r.ReadPod(a_state.dragonborn.dragonSoulsStored) ||
            !r.ReadPod(a_state.dragonborn.honorScore) ||
            !r.ReadPod(a_state.dragonborn.ruthlessnessScore) ||
            !r.ReadPod(statusU8) ||
            !r.ReadPod(a_state.dragonborn.convalescenceEndDay) ||
            !r.ReadPod(a_state.dragonborn.timesFallen) ||
            !r.ReadPod(a_state.alduinThreat.threatPercent) ||
            !r.ReadPod(a_state.alduinThreat.escalationEvents) ||
            !r.ReadBool(a_state.alduinThreat.worldCrisisActive) ||
            !r.ReadPod(a_state.alduinThreat.ambushCadenceMultiplier) ||
            !r.ReadPod(keyCount) || keyCount > kMaxVecItems)
        {
            return false;
        }

        if (!IsFiniteNonNeg(a_state.clock.gameDaysPassed) ||
            !IsFiniteNonNeg(a_state.clock.helgenExitDay) ||
            !IsFiniteNonNeg(a_state.clock.nodeEnteredDay) ||
            !IsFiniteNonNeg(a_state.clock.restHoldUntilDay) ||
            !IsFiniteNonNeg(a_state.dragonborn.honorScore) ||
            !IsFiniteNonNeg(a_state.dragonborn.ruthlessnessScore) ||
            !IsFiniteNonNeg(a_state.dragonborn.convalescenceEndDay) ||
            !IsFiniteNonNeg(a_state.alduinThreat.threatPercent) ||
            !std::isfinite(a_state.alduinThreat.ambushCadenceMultiplier) ||
            !TryDecodeEnum(tierU8, static_cast<std::uint8_t>(SimulationTier::Micro), a_state.simulationTier) ||
            !TryDecodeEnum(armorU8, static_cast<std::uint8_t>(ArmorTier::Dragonbone), a_state.dragonborn.armorTier) ||
            !TryDecodeEnum(statusU8, static_cast<std::uint8_t>(DragonbornStatus::CampaignComplete), a_state.dragonborn.status))
        {
            return false;
        }

        a_state.clearedAftermathKeys.clear();
        a_state.clearedAftermathKeys.reserve(keyCount);
        for (std::uint32_t i = 0; i < keyCount; ++i)
        {
            std::string k;
            if (!r.ReadString(k))
            {
                return false;
            }
            a_state.clearedAftermathKeys.push_back(std::move(k));
        }

        if (a_version >= 5u)
        {
            std::uint8_t climaxU8 = 0;
            std::uint32_t cellCount = 0;
            if (!r.ReadPod(climaxU8) ||
                !r.ReadBool(a_state.earnedSkuldafnPassage) ||
                !r.ReadBool(a_state.legendEndingTriggered) ||
                !r.ReadPod(a_state.sovngardeVictoryDay) ||
                !r.ReadPod(cellCount) || cellCount > kMaxVecItems)
            {
                return false;
            }
            if (!TryDecodeEnum(climaxU8, static_cast<std::uint8_t>(ClimaxOutcome::LegendEnding), a_state.climaxOutcome) ||
                !IsFiniteNonNeg(a_state.sovngardeVictoryDay))
            {
                return false;
            }
            a_state.appliedAftermathCellIds.clear();
            a_state.appliedAftermathCellIds.reserve(cellCount);
            for (std::uint32_t i = 0; i < cellCount; ++i)
            {
                std::uint32_t cid = 0;
                if (!r.ReadPod(cid))
                {
                    return false;
                }
                a_state.appliedAftermathCellIds.push_back(cid);
            }
        }
        else
        {
            a_state.climaxOutcome = ClimaxOutcome::Undecided;
            a_state.earnedSkuldafnPassage = false;
            a_state.legendEndingTriggered = false;
            a_state.sovngardeVictoryDay = 0.0;
            a_state.appliedAftermathCellIds.clear();
        }

        if (a_version >= 6u)
        {
            std::uint8_t adoptU8 = 0;
            std::uint32_t snapCount = 0;
            std::uint32_t wallRefCount = 0;
            if (!r.ReadPod(adoptU8) ||
                !r.ReadBool(a_state.adoptedMidSave) ||
                !r.ReadBool(a_state.preserveExistingPlayerShouts) ||
                !r.ReadBool(a_state.uninstallPrepared) ||
                !r.ReadPod(a_state.baselineNodeIndex) ||
                !r.ReadPod(snapCount) || snapCount > kMaxVecItems)
            {
                return false;
            }
            if (!TryDecodeEnum(adoptU8, static_cast<std::uint8_t>(SaveAdoptionKind::PostAlduinEpilogue), a_state.adoptionKind))
            {
                return false;
            }
            a_state.baselineVanillaQuests.clear();
            a_state.baselineVanillaQuests.reserve(snapCount);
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
                a_state.baselineVanillaQuests.push_back(q);
            }

            if (!r.ReadPod(wallRefCount) || wallRefCount > kMaxVecItems)
            {
                return false;
            }
            a_state.silencedWordWallRefIds.clear();
            a_state.silencedWordWallRefIds.reserve(wallRefCount);
            for (std::uint32_t i = 0; i < wallRefCount; ++i)
            {
                std::uint32_t wid = 0;
                if (!r.ReadPod(wid))
                {
                    return false;
                }
                a_state.silencedWordWallRefIds.push_back(wid);
            }
        }
        else
        {
            a_state.adoptionKind = SaveAdoptionKind::FreshNewGame;
            a_state.adoptedMidSave = false;
            a_state.preserveExistingPlayerShouts = false;
            a_state.uninstallPrepared = false;
            a_state.baselineNodeIndex = 0;
            a_state.baselineVanillaQuests.clear();
            a_state.silencedWordWallRefIds.clear();
        }
        return r.AtEnd();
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
        if (a_bytes.empty() || a_bytes.size() > kMaxRecordBytes ||
            (a_version < 1u || a_version > 6u))
        {
            return false;
        }
        Reader r(a_bytes);
        if (!r.ReadPod(a_state.maxUnlockedSlots))
        {
            return false;
        }
        for (auto& s : a_state.slots)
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
            if (!TryDecodeEnum(roleU8, static_cast<std::uint8_t>(FollowerRole::Scout), s.role) ||
                !std::isfinite(s.trust) ||
                !std::isfinite(s.combatContribution))
            {
                return false;
            }
        }

        std::uint8_t standingU8 = 0;
        std::uint8_t prefRoleU8 = 0;
        if (!r.ReadPod(a_state.telemetry.aerialDamageTaken) ||
            !r.ReadPod(a_state.telemetry.flankStaggers) ||
            !r.ReadPod(a_state.telemetry.potionsBurned) ||
            !r.ReadPod(a_state.telemetry.ambushCount) ||
            !r.ReadPod(a_state.telemetry.dragonsSlain) ||
            !r.ReadPod(a_state.telemetry.battlesSurvivedTogether) ||
            !r.ReadPod(a_state.playerWorthinessScore) ||
            !r.ReadPod(standingU8) ||
            !r.ReadPod(a_state.playerFriendlyFireStrikes) ||
            !r.ReadBool(a_state.playerBattleWitnessedWatchtower) ||
            !r.ReadPod(prefRoleU8) ||
            !r.ReadString(a_state.playerName) ||
            !r.ReadPod(a_state.playerLevel))
        {
            return false;
        }
        if (!IsFiniteNonNeg(a_state.telemetry.aerialDamageTaken) ||
            !std::isfinite(a_state.playerWorthinessScore) ||
            !TryDecodeEnum(standingU8, static_cast<std::uint8_t>(StandingRank::Lieutenant), a_state.playerStanding) ||
            !TryDecodeEnum(prefRoleU8, static_cast<std::uint8_t>(FollowerRole::Scout), a_state.playerPreferredRole))
        {
            return false;
        }
        a_state.fallenNpcCandidates.clear();
        if (a_version >= 4u)
        {
            std::uint32_t deadCount = 0;
            if (!r.ReadPod(deadCount) || deadCount > kMaxVecItems)
            {
                return false;
            }
            a_state.fallenNpcCandidates.reserve(deadCount);
            for (std::uint32_t i = 0; i < deadCount; ++i)
            {
                std::string nm;
                if (!r.ReadString(nm))
                {
                    return false;
                }
                a_state.fallenNpcCandidates.push_back(std::move(nm));
            }
        }
        return r.AtEnd();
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
        if (a_bytes.empty() || a_bytes.size() > kMaxRecordBytes)
        {
            return false;
        }
        Reader r(a_bytes);
        std::uint8_t healthU8 = 0;
        std::uint32_t fallenCount = 0;

        if (!r.ReadPod(healthU8) ||
            !r.ReadPod(a_state.playerBleedoutRemainingSec) ||
            !r.ReadPod(a_state.playerInjuryEndDay) ||
            !r.ReadPod(a_state.playerInjuryStacks) ||
            !r.ReadPod(fallenCount) || fallenCount > kMaxVecItems)
        {
            return false;
        }
        if (!TryDecodeEnum(healthU8, static_cast<std::uint8_t>(PlayerHealthState::Dead), a_state.playerHealthState) ||
            !IsFiniteNonNeg(a_state.playerBleedoutRemainingSec) ||
            !IsFiniteNonNeg(a_state.playerInjuryEndDay))
        {
            return false;
        }

        a_state.hallOfTheFallen.clear();
        a_state.hallOfTheFallen.reserve(fallenCount);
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
            a_state.hallOfTheFallen.push_back(std::move(rec));
        }
        return r.AtEnd();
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
        if (a_bytes.empty() || a_bytes.size() > kMaxRecordBytes)
        {
            return false;
        }
        Reader r(a_bytes);
        std::uint32_t dragCount = 0;
        std::uint32_t wallCount = 0;
        std::uint32_t ledCount = 0;

        if (!r.ReadPod(a_state.broadsheetIssue) ||
            !r.ReadString(a_state.latestBroadsheetText) ||
            !r.ReadPod(dragCount) || dragCount > kMaxVecItems)
        {
            return false;
        }

        a_state.unclaimedDragons.clear();
        a_state.unclaimedDragons.reserve(dragCount);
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
            a_state.unclaimedDragons.push_back(std::move(d));
        }

        if (!r.ReadPod(wallCount) || wallCount > kMaxVecItems)
        {
            return false;
        }
        a_state.wordWallSightings.clear();
        a_state.wordWallSightings.reserve(wallCount);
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
            a_state.wordWallSightings.push_back(std::move(w));
        }

        if (!r.ReadPod(ledCount) || ledCount > kMaxVecItems)
        {
            return false;
        }
        a_state.trackersLedger.clear();
        a_state.trackersLedger.reserve(ledCount);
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
            a_state.trackersLedger.push_back(std::move(e));
        }

        return r.AtEnd();
    }
} // namespace TrueBlood::Core
