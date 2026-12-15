#pragma once

#include "Core/Types.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace TrueBlood::Core
{
    namespace VanillaMQ
    {
        inline constexpr std::uint32_t kMQ101 = 0x0003372Bu;
        inline constexpr std::uint32_t kMQ102 = 0x0004E50Du;
        inline constexpr std::uint32_t kMQ102A = 0x0002BF9Cu;
        inline constexpr std::uint32_t kMQ102B = 0x0002610Au;
        inline constexpr std::uint32_t kMQ103 = 0x000D0800u;
        inline constexpr std::uint32_t kMQ104 = 0x0002610Cu;
        inline constexpr std::uint32_t kMQ105 = 0x000242BAu;
        inline constexpr std::uint32_t kMQ105Ustengrav = 0x000713DCu;
        inline constexpr std::uint32_t kMQ106 = 0x00032926u;
        inline constexpr std::uint32_t kMQ201 = 0x00035D5Fu;
        inline constexpr std::uint32_t kMQ202 = 0x00036191u;
        inline constexpr std::uint32_t kMQ203 = 0x00036192u;
        inline constexpr std::uint32_t kMQ204 = 0x0002D515u;
        inline constexpr std::uint32_t kMQ205 = 0x0002D516u;
        inline constexpr std::uint32_t kMQ206 = 0x00036193u;
        inline constexpr std::uint32_t kMQ301 = 0x00044C56u;
        inline constexpr std::uint32_t kMQ302 = 0x00045923u;
        inline constexpr std::uint32_t kMQ303 = 0x00046EF0u;
        inline constexpr std::uint32_t kMQ304 = 0x00046EF1u;
        inline constexpr std::uint32_t kMQ305 = 0x00046EF2u;
        inline constexpr std::uint32_t kMQ306 = 0x00046EF3u;
        inline constexpr std::uint32_t kMQKillDragon = 0x00035D56u;
        inline constexpr std::uint32_t kMS13GoldenClaw = 0x00039645u;
    } // namespace VanillaMQ

    struct ReconciliationPlan
    {
        SaveAdoptionKind kind{SaveAdoptionKind::FreshNewGame};
        std::uint32_t targetNodeIndex{0};
        std::uint32_t completedMilestonesCount{0};
        std::uint32_t remainingQuestsCount{14};
        bool watchtowerAlreadyDone{false};
        bool whiterunGateAlreadyOpen{false};
        bool alduinAlreadyDefeated{false};
        double veteranWorthinessGrant{0.0};
        std::vector<std::uint32_t> questsToSuppress;
        std::uint32_t nextVanillaQuestToResumeOnUninstall{0};
    };

    class SaveStateReconciler
    {
    public:
        [[nodiscard]] static const std::array<std::uint32_t, 22>& CanonicalMainQuestIds() noexcept;

        /// Editor IDs suppressed on player (includes MQ102/MQ103 variants AND MS13 "The Golden Claw"
        /// so Lucan/Alvor/Gerdur do not push Bleak Falls Barrow on a non-Dragonborn follower).
        [[nodiscard]] static const std::array<const char*, 24>& SuppressedQuestEditorIds() noexcept;

        [[nodiscard]] static ReconciliationPlan Analyze(
            const std::vector<VanillaQuestSnapshot>& a_snapshots);

        [[nodiscard]] static std::uint32_t ComputeUninstallRestoreQuestId(
            std::uint32_t a_currentNodeIndex,
            const std::vector<VanillaQuestSnapshot>& a_baseline) noexcept;
    };
} // namespace TrueBlood::Core
