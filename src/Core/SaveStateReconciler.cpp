#include "Core/SaveStateReconciler.hpp"

#include <algorithm>

namespace TrueBlood::Core
{
    namespace
    {
        [[nodiscard]] const VanillaQuestSnapshot* FindSnapshot(
            const std::vector<VanillaQuestSnapshot>& a_snapshots,
            std::uint32_t a_formId) noexcept
        {
            for (const auto& s : a_snapshots)
            {
                if (s.formId == a_formId)
                {
                    return &s;
                }
            }
            return nullptr;
        }

        [[nodiscard]] bool IsQuestCompletedOrPast(
            const std::vector<VanillaQuestSnapshot>& a_snapshots,
            std::uint32_t a_formId,
            std::uint16_t a_minStage = 0xFFFFu) noexcept
        {
            const auto* s = FindSnapshot(a_snapshots, a_formId);
            if (!s)
            {
                return false;
            }
            if (s->wasCompleted)
            {
                return true;
            }
            return a_minStage != 0xFFFFu && s->stage >= a_minStage;
        }

        [[nodiscard]] bool IsQuestCompleted(
            const std::vector<VanillaQuestSnapshot>& a_snapshots,
            std::uint32_t a_formId) noexcept
        {
            return IsQuestCompletedOrPast(a_snapshots, a_formId, 0xFFFFu);
        }

        [[nodiscard]] std::uint32_t DefaultVanillaQuestForNode(std::uint32_t a_nodeIndex) noexcept
        {
            switch (a_nodeIndex)
            {
            case 0:
            case 1:
                return VanillaMQ::kMQ102;
            case 2:
                return VanillaMQ::kMQ103;
            case 3:
            case 4:
                return VanillaMQ::kMQ104;
            case 5:
                return VanillaMQ::kMQ105;
            case 6:
                return VanillaMQ::kMQ105Ustengrav;
            case 7:
                return VanillaMQ::kMQ106;
            case 8:
                return VanillaMQ::kMQ201;
            case 9:
                return VanillaMQ::kMQ202;
            case 10:
                return VanillaMQ::kMQ203;
            case 11:
                return VanillaMQ::kMQ204;
            case 12:
                return VanillaMQ::kMQ301;
            case 13:
                return VanillaMQ::kMQ304;
            default:
                return VanillaMQ::kMQ305;
            }
        }
    } // namespace

    const std::array<std::uint32_t, 22>& SaveStateReconciler::CanonicalMainQuestIds() noexcept
    {
        static constexpr std::array<std::uint32_t, 22> kQuests = {
            VanillaMQ::kMQ101,
            VanillaMQ::kMQ102,
            VanillaMQ::kMQ102A,
            VanillaMQ::kMQ102B,
            VanillaMQ::kMQ103,
            VanillaMQ::kMQ104,
            VanillaMQ::kMQ105,
            VanillaMQ::kMQ105Ustengrav,
            VanillaMQ::kMQ106,
            VanillaMQ::kMQ201,
            VanillaMQ::kMQ202,
            VanillaMQ::kMQ203,
            VanillaMQ::kMQ204,
            VanillaMQ::kMQ205,
            VanillaMQ::kMQ206,
            VanillaMQ::kMQ301,
            VanillaMQ::kMQ302,
            VanillaMQ::kMQ303,
            VanillaMQ::kMQ304,
            VanillaMQ::kMQ305,
            VanillaMQ::kMQ306,
            VanillaMQ::kMQKillDragon
        };
        return kQuests;
    }

    const std::array<const char*, 24>& SaveStateReconciler::SuppressedQuestEditorIds() noexcept
    {
        static constexpr std::array<const char*, 24> kEditorIds = {
            "MQ102",
            "MQ102A",
            "MQ102B",
            "MQ103",
            "MQ103A",
            "MQ103B",
            "MQ104",
            "MQ105",
            "MQ105Ustengrav",
            "MQ106",
            "MQ201",
            "MQ202",
            "MQ203",
            "MQ204",
            "MQ205",
            "MQ206",
            "MQ301",
            "MQ302",
            "MQ303",
            "MQ304",
            "MQ305",
            "MQ306",
            "MQKillDragon",
            "MS13"
        };
        return kEditorIds;
    }

    ReconciliationPlan SaveStateReconciler::Analyze(
        const std::vector<VanillaQuestSnapshot>& a_snapshots)
    {
        ReconciliationPlan plan{};

        const auto* mq101 = FindSnapshot(a_snapshots, VanillaMQ::kMQ101);
        const bool helgenDone =
            mq101 && (mq101->wasCompleted || mq101->stage >= 900u);

        // Case D: Post-Alduin Save ONLY when MQ305 (Alduin killed) is genuinely completed/stage>=200
        // OR MQ306 (Sovngarde Epilogue) is genuinely completed or actively running with enabled flag.
        // Note: Never trust wasRunning alone at stage 0 with !wasEnabled (CommonLib TESQuest::IsRunning() trap!).
        const auto* mq306 = FindSnapshot(a_snapshots, VanillaMQ::kMQ306);
        const bool mq306ActuallyActive =
            mq306 && (mq306->wasCompleted || (mq306->wasEnabled && mq306->wasRunning && mq306->stage >= 10u));
        const bool alduinDone =
            IsQuestCompletedOrPast(a_snapshots, VanillaMQ::kMQ305, 200u) ||
            mq306ActuallyActive;
        if (alduinDone)
        {
            plan.kind = SaveAdoptionKind::PostAlduinEpilogue;
            plan.targetNodeIndex = 14u;
            plan.completedMilestonesCount = 14u;
            plan.remainingQuestsCount = 0u;
            plan.watchtowerAlreadyDone = true;
            plan.whiterunGateAlreadyOpen = true;
            plan.alduinAlreadyDefeated = true;
            plan.veteranWorthinessGrant = 90.0;
            plan.nextVanillaQuestToResumeOnUninstall = 0u;
            return plan;
        }

        const bool watchtowerDone =
            IsQuestCompletedOrPast(a_snapshots, VanillaMQ::kMQ104, 160u);

        // Case A: Fresh Helgen start (MQ101 still active and Watchtower not done)
        if (!helgenDone && !watchtowerDone &&
            !IsQuestCompleted(a_snapshots, VanillaMQ::kMQ102) &&
            !IsQuestCompleted(a_snapshots, VanillaMQ::kMQ103))
        {
            plan.kind = SaveAdoptionKind::FreshNewGame;
            plan.targetNodeIndex = 0u;
            plan.completedMilestonesCount = 0u;
            plan.remainingQuestsCount = 14u;
            plan.nextVanillaQuestToResumeOnUninstall = VanillaMQ::kMQ102;
            return plan;
        }

        // Case C: Mid-Main-Quest Save (MQ104 through MQ304)
        if (watchtowerDone)
        {
            std::uint32_t node = 5u; // HighHrothgar
            std::uint32_t completedBeats = 3u;
            if (IsQuestCompleted(a_snapshots, VanillaMQ::kMQ105))
            {
                node = std::max(node, 6u); // Ustengrav
                ++completedBeats;
            }
            if (IsQuestCompleted(a_snapshots, VanillaMQ::kMQ105Ustengrav))
            {
                node = std::max(node, 7u); // Kynesgrove
                ++completedBeats;
            }
            if (IsQuestCompleted(a_snapshots, VanillaMQ::kMQ106))
            {
                node = std::max(node, 8u); // ThalmorEmbassy
                ++completedBeats;
            }
            if (IsQuestCompleted(a_snapshots, VanillaMQ::kMQ201))
            {
                node = std::max(node, 9u); // RiftenRatway
                ++completedBeats;
            }
            if (IsQuestCompleted(a_snapshots, VanillaMQ::kMQ202))
            {
                node = std::max(node, 10u); // SkyHavenTemple
                ++completedBeats;
            }
            if (IsQuestCompleted(a_snapshots, VanillaMQ::kMQ203))
            {
                node = std::max(node, 11u); // ThroatOfTheWorld
                ++completedBeats;
            }
            if (IsQuestCompleted(a_snapshots, VanillaMQ::kMQ204) ||
                IsQuestCompleted(a_snapshots, VanillaMQ::kMQ205) ||
                IsQuestCompleted(a_snapshots, VanillaMQ::kMQ206))
            {
                node = std::max(node, 12u); // DragonsreachTrap
                ++completedBeats;
            }
            if (IsQuestCompleted(a_snapshots, VanillaMQ::kMQ301) ||
                IsQuestCompleted(a_snapshots, VanillaMQ::kMQ302))
            {
                node = std::max(node, 13u); // Skuldafn
                ++completedBeats;
            }
            if (IsQuestCompleted(a_snapshots, VanillaMQ::kMQ303) ||
                IsQuestCompleted(a_snapshots, VanillaMQ::kMQ304))
            {
                node = std::max(node, 13u); // Keep at Skuldafn portal until MQ305 (Alduin slain) completes
                ++completedBeats;
            }

            plan.kind = SaveAdoptionKind::MidCampaignAdopted;
            plan.targetNodeIndex = node;
            plan.completedMilestonesCount = std::min<std::uint32_t>(completedBeats, 13u);
            plan.remainingQuestsCount = (node >= 14u) ? 0u : (15u - node);
            plan.watchtowerAlreadyDone = true;
            plan.whiterunGateAlreadyOpen = true;
            plan.veteranWorthinessGrant = 45.0 + std::min(45.0, static_cast<double>(node - 5u) * 6.0);

            for (const auto qid : CanonicalMainQuestIds())
            {
                if (qid == VanillaMQ::kMQ101)
                {
                    continue;
                }
                if (qid == VanillaMQ::kMQKillDragon || !IsQuestCompleted(a_snapshots, qid))
                {
                    plan.questsToSuppress.push_back(qid);
                }
            }
            plan.nextVanillaQuestToResumeOnUninstall =
                ComputeUninstallRestoreQuestId(node, a_snapshots);
            return plan;
        }

        // Case B: Post-Helgen, Pre-Watchtower Save
        std::uint32_t preNode = 1u; // Riverwood (all 14 quests remain!)
        std::uint32_t preBeats = 0u;
        double worthiness = 10.0;
        if (IsQuestCompleted(a_snapshots, VanillaMQ::kMQ102) ||
            IsQuestCompleted(a_snapshots, VanillaMQ::kMQ102A) ||
            IsQuestCompleted(a_snapshots, VanillaMQ::kMQ102B))
        {
            preNode = 2u; // BleakFallsBarrow
            preBeats = 1u;
            worthiness = 15.0;
        }
        if (IsQuestCompleted(a_snapshots, VanillaMQ::kMQ103))
        {
            preNode = 3u; // WhiterunGate
            preBeats = 2u;
            worthiness = 20.0;
        }

        plan.kind = SaveAdoptionKind::PreWatchtowerAdopted;
        plan.targetNodeIndex = preNode;
        plan.completedMilestonesCount = preBeats;
        plan.remainingQuestsCount = 15u - preNode;
        plan.watchtowerAlreadyDone = false;
        plan.whiterunGateAlreadyOpen = (preNode >= 3u);
        plan.veteranWorthinessGrant = worthiness;

        for (const auto qid : CanonicalMainQuestIds())
        {
            if (qid == VanillaMQ::kMQ101)
            {
                continue;
            }
            if (qid == VanillaMQ::kMQKillDragon || !IsQuestCompleted(a_snapshots, qid))
            {
                plan.questsToSuppress.push_back(qid);
            }
        }
        plan.nextVanillaQuestToResumeOnUninstall =
            ComputeUninstallRestoreQuestId(preNode, a_snapshots);
        return plan;
    }

    std::uint32_t SaveStateReconciler::ComputeUninstallRestoreQuestId(
        std::uint32_t a_currentNodeIndex,
        const std::vector<VanillaQuestSnapshot>& a_baseline) noexcept
    {
        if (a_currentNodeIndex >= 14u)
        {
            return 0u;
        }

        static constexpr std::array<std::uint32_t, 14> kOrderedChain = {
            VanillaMQ::kMQ102,
            VanillaMQ::kMQ103,
            VanillaMQ::kMQ104,
            VanillaMQ::kMQ105,
            VanillaMQ::kMQ105Ustengrav,
            VanillaMQ::kMQ106,
            VanillaMQ::kMQ201,
            VanillaMQ::kMQ202,
            VanillaMQ::kMQ203,
            VanillaMQ::kMQ204,
            VanillaMQ::kMQ301,
            VanillaMQ::kMQ304,
            VanillaMQ::kMQ305,
            VanillaMQ::kMQ306
        };

        const std::uint32_t preferred = DefaultVanillaQuestForNode(a_currentNodeIndex);
        bool pastPreferred = false;
        for (const auto qid : kOrderedChain)
        {
            if (qid == preferred)
            {
                pastPreferred = true;
            }
            if (pastPreferred && !IsQuestCompleted(a_baseline, qid))
            {
                return qid;
            }
        }
        return preferred;
    }
} // namespace TrueBlood::Core
