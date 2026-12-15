#pragma once

#include "Core/Config.hpp"
#include "Core/SimulationSeam.hpp"
#include "Core/Types.hpp"

#include <array>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace RE
{
    class Actor;
    class TESObjectREFR;
}

namespace TrueBlood::Engine
{
    struct ActorAiSnapshot
    {
        bool valid{false};
        std::uint32_t formId{0};
        std::string name;
        std::string processLevel{"Unknown"};
        std::uint32_t currentPackageFormId{0};
        std::uint32_t linkedRefFormId{0};
        std::uint32_t combatStyleFormId{0};
        bool inCombat{false};
        bool bleedingOut{false};
        std::uint8_t aggression{0};
        std::uint8_t confidence{0};
        std::uint8_t assistance{0};
        float posX{0.0f};
        float posY{0.0f};
        float posZ{0.0f};
        bool stuckFlagged{false};
    };

    class AiMasteryBridge
    {
    public:
        static AiMasteryBridge& Get();

        /// Reads native AIProcess, TESPackage, LinkedRef, TESCombatStyle, and AIDATA from a live actor.
        [[nodiscard]] ActorAiSnapshot InspectActorAI(RE::Actor* a_actor);

        /// 3D forward cone check to prevent Dragonborn Unrelenting Force from ragdolling allies.
        [[nodiscard]] bool IsForwardConeClearOfAllies(
            RE::Actor* a_caster,
            const std::vector<RE::Actor*>& a_allies,
            float a_maxRange = 1400.0f,
            float a_halfAngleDegrees = 28.0f) const noexcept;

        /// StuckWatchdog: tracks displacement over ticks; returns true if actor appears wedged.
        bool UpdateStuckWatchdog(RE::Actor* a_actor, double a_elapsedSeconds);

        /// Ensures the physical Nord Dragonborn actor is spawned & placed at the target landmark.
        RE::Actor* EnsureDragonbornActor(std::uint32_t a_landmarkFormId,
                                         std::uint32_t& a_inOutRefFormId);

        /// Spawns or locates Mirmulnir at Western Watchtower and engages the Nord Dragonborn.
        RE::Actor* SpawnOrLocateMirmulnir(std::uint32_t& a_inOutMirmulnirRefId,
                                          RE::Actor* a_dragonborn);

        /// Ensures starter dispatch/ledger books and signals courier delivery HUD/audio cue.
        void DeliverCourierDispatchNotice();

        /// Applies native LinkedRef + RunOnce TESPackage handoff and triggers EvaluatePackage().
        bool ApplyNativePackage(RE::Actor* a_actor,
                                RE::TESObjectREFR* a_targetMarker,
                                Core::PackageIntent a_intent);

        /// Moves actor to target landmark ONLY when SeamDecision::allowMacroTeleport is true.
        bool ApplyMacroMoveIfSafe(RE::Actor* a_actor,
                                  RE::TESObjectREFR* a_targetMarker,
                                  const Core::SeamDecision& a_seam);

        void ApplyShoutUnlock(RE::Actor* a_actor, Core::ShoutId a_shout);
        void ApplyArmorTier(RE::Actor* a_actor, Core::ArmorTier a_tier);
        void ApplyHeroLevelScaling(RE::Actor* a_actor,
                                   std::uint16_t a_targetLevel,
                                   std::uint16_t& a_inOutAppliedLevel);
        void FlushPendingVisualRefreshes();
        bool ApplyCompanyAntiBlockingNudge(RE::Actor* a_dragonborn,
                                           const std::array<Core::FollowerSlot, 4>& a_slots,
                                           double a_elapsedSeconds);
        bool IssueSquadOrderNow(RE::Actor* a_dragonborn,
                                const std::array<Core::FollowerSlot, 4>& a_slots,
                                std::string_view a_order);
        void EvaluateShoutSafetyInCombat(RE::Actor* a_dragonborn,
                                         const std::array<Core::FollowerSlot, 4>& a_slots);
        void GiveStarterIntelBooksIfMissing();
        bool TryInjectLivingBookMenu(bool a_isNote, const std::string& a_markup) noexcept;

        /// Spawns or locates an NPC rival companion and assigns TBD_CompanyFaction + FollowLeader.
        RE::Actor* SpawnOrLocateCompanion(RE::TESNPC* a_baseNpc,
                                          RE::Actor* a_dragonborn,
                                          std::uint32_t& a_inOutRefId);

        /// Checks Dragonborn, 0->4 company followers, AND player's personal vanilla follower
        /// (CurrentFollowerFaction, read-only) for nearby non-combat rescue.
        [[nodiscard]] bool TryRescuePlayerFromNearbyAllies(
            RE::Actor* a_dragonborn,
            const std::array<Core::FollowerSlot, 4>& a_slots);

        void ApplyPlayerBleedoutVisuals(bool a_enter);
        void ApplyPlayerTraumaSpell(bool a_apply);
        void ExecutePlayerStandardTrueDeath();
        void ExecuteLineageModeReset(const std::string& a_fallenName, double a_advanceDays);
        void ExecuteLegendEndingVisuals(std::uint32_t& a_inOutDragonbornRefFormId);
        bool TravelToSkuldafnWithCompany(RE::Actor* a_dragonborn,
                                         const std::array<Core::FollowerSlot, 4>& a_slots);
        void ExecuteCleanUninstallTeardown(const Core::PersistentState& a_state,
                                           std::uint32_t a_resumeQuestId);

        void LootDragonCorpse(RE::Actor* a_dragon, RE::Actor* a_dragonborn);
        void LootNearbyTreasureAndItems(RE::Actor* a_dragonborn, double a_elapsedSeconds);
        void ApplyGoldSpendInWorld(RE::Actor* a_dragonborn,
                                   std::uint32_t a_goldCost,
                                   std::uint32_t a_potionsToAdd,
                                   std::string_view a_purpose);

        void DriveDragonbornDailyRoutine(RE::Actor* a_dragonborn,
                                         Core::DailyRoutineActivity a_activity,
                                         std::uint32_t a_nodeMarkerFormId,
                                         std::string_view a_hold,
                                         bool a_flyOnWallNarration,
                                         bool a_enableWildernessCamping,
                                         std::uint32_t& a_inOutCampFireRefId,
                                         std::uint32_t& a_inOutCampBedrollRefId,
                                         double a_elapsedSeconds);

        void PackUpOutdoorCamp(std::uint32_t& a_inOutCampFireRefId,
                               std::uint32_t& a_inOutCampBedrollRefId);

        bool UpdateLastKnownMapMarker(const Core::LastKnownSightingState& a_sighting,
                                      std::uint32_t& a_inOutMarkerRefId,
                                      RE::Actor* a_dragonborn,
                                      std::uint32_t a_nodeLandmarkFormId = 0u);

        void EvaluateGenerousFollowerProvision(RE::Actor* a_dragonborn,
                                               bool a_playerInRoster,
                                               double a_elapsedSeconds);

        /// Dispatches Core DMDirectives cleanly onto the Skyrim engine.
        void ExecuteDirectives(
            const std::vector<Core::DMDirective>& a_directives,
            const Core::SeamDecision& a_seam,
            const Core::RuntimeConfig& a_config,
            const Core::LastKnownSightingState& a_lastKnownSighting,
            std::uint32_t a_nodeLandmarkFormId,
            std::uint32_t& a_inOutDragonbornRefFormId,
            std::uint32_t& a_inOutMirmulnirRefFormId,
            std::uint16_t& a_inOutAppliedScaledLevel,
            std::uint32_t& a_inOutMapMarkerRefId,
            std::vector<std::pair<std::uint8_t, std::uint32_t>>& a_outBoundSlots);

        void ResetWatchdogs();

    private:
        AiMasteryBridge() = default;

        struct WatchdogEntry
        {
            float lastX{0.0f};
            float lastY{0.0f};
            float lastZ{0.0f};
            double stalledSeconds{0.0};
            bool initialized{false};
        };

        mutable std::mutex _stateMutex;
        std::unordered_map<std::uint32_t, WatchdogEntry> _watchdogs;
        std::unordered_set<std::uint32_t> _pendingVisualRefreshIds;
        std::unordered_set<std::uint32_t> _lootedContainers;
        double _antiBlockCooldownSec{0.0};
        double _lootCooldownSec{0.0};
        double _routineCooldownSec{0.0};
        double _provisionCooldownSec{0.0};
        Core::DailyRoutineActivity _lastObservedActivity{Core::DailyRoutineActivity::QuestingAndMarch};
        bool _hasObservedActivity{false};
    };
} // namespace TrueBlood::Engine
