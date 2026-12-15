#pragma once

#include "Core/Types.hpp"
#include "PCH.h"

#include <cstdint>
#include <vector>

namespace TrueBlood::Engine
{
    class VanillaWorldBridge final : public RE::BSTEventSink<RE::TESQuestStageEvent>,
                                     public RE::BSTEventSink<RE::TESDeathEvent>,
                                     public RE::BSTEventSink<RE::TESHitEvent>,
                                     public RE::BSTEventSink<RE::TESTopicInfoEvent>,
                                     public RE::BSTEventSink<RE::MenuOpenCloseEvent>,
                                     public RE::BSTEventSink<RE::DragonSoulsGained::Event>,
                                     public RE::BSTEventSink<RE::TESCellFullyLoadedEvent>
    {
    public:
        static VanillaWorldBridge& Get();

        void RegisterEventSinks();
        void ResolveThinPluginForms();
        void ResetSessionState();
        void EnsureCustomDialogueQuestsRunning();

        static void SuppressPlayerMainQuest();
        static void SuppressUncompletedMainQuests(bool a_zeroDragonSouls);
        [[nodiscard]] static std::vector<Core::VanillaQuestSnapshot> SnapshotVanillaMainQuests();
        static void RestoreVanillaMainQuestsForUninstall(
            const std::vector<Core::VanillaQuestSnapshot>& a_baseline,
            std::uint32_t a_resumeQuestId);
        static void UnlockWhiterunGate();
        static void EnableWorldDragonsAndLiftCivilWar();
        static void PlayGreybeardThunder();
        static void ScrubPlayerDragonSoulEffects();
        static void WarmDragonAbsorbAssets();

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESQuestStageEvent* a_event,
            RE::BSTEventSource<RE::TESQuestStageEvent>* a_source) override;

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESDeathEvent* a_event,
            RE::BSTEventSource<RE::TESDeathEvent>* a_source) override;

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESHitEvent* a_event,
            RE::BSTEventSource<RE::TESHitEvent>* a_source) override;

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESTopicInfoEvent* a_event,
            RE::BSTEventSource<RE::TESTopicInfoEvent>* a_source) override;

        RE::BSEventNotifyControl ProcessEvent(
            const RE::MenuOpenCloseEvent* a_event,
            RE::BSTEventSource<RE::MenuOpenCloseEvent>* a_source) override;

        RE::BSEventNotifyControl ProcessEvent(
            const RE::DragonSoulsGained::Event* a_event,
            RE::BSTEventSource<RE::DragonSoulsGained::Event>* a_source) override;

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESCellFullyLoadedEvent* a_event,
            RE::BSTEventSource<RE::TESCellFullyLoadedEvent>* a_source) override;

    private:
        VanillaWorldBridge() = default;
        bool _registered{false};
    };
} // namespace TrueBlood::Engine
