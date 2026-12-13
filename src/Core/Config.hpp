#pragma once

#include "Core/Types.hpp"

#include <cstdint>
#include <filesystem>
#include <string>

namespace TrueBlood::Core
{
    struct RuntimeConfig
    {
        bool enabled{true};
        PacingMode pacingMode{PacingMode::Elastic};
        MortalityMode mortalityMode{MortalityMode::Standard};
        VulnerabilityMode vulnerabilityMode{VulnerabilityMode::HeroicRetreat};
        double tickIntervalSeconds{1.5};
        int logLevel{2};
        bool enableDungeonAftermath{true};
        bool enableMidSaveAdoption{true};
        bool preserveExistingPlayerShoutsOnMidSave{true};

        bool enableConsoleCommands{true};
        bool useModalRumorDialog{false};
        std::uint32_t configPanelHotkey{68}; // DIK_F10
        std::uint32_t squadOrderHotkey{34};  // DIK_G
        bool enableTrueGazeCooperation{true};

        double watchtowerWindowStartDays{2.0};
        double watchtowerWindowEndDays{4.0};
        double postWatchtowerSpeedMultiplier{1.65};
        std::int32_t asymmetricLevelOffset{8};

        std::uint8_t maxFollowers{4};
        std::uint32_t friendlyFireGraceHits{3};
        bool enableCompanyAntiBlocking{true};

        double playerBleedoutSeconds{22.0};
        double dragonbornRecoveryDays{3.0};
        double lineageClockAdvanceDays{3.5};

        std::string dragonbornName{"Hrolfrik Storm-Blade"};
        std::uint16_t dragonbornInitialLevel{11};
        std::array<std::uint16_t, 3> actLevelFloors{11, 20, 32};
        std::array<std::uint16_t, 3> actLevelCeilings{24, 42, 60};
        double temperamentPragmatism{0.75};
        double temperamentHonor{0.65};
        double temperamentRuthlessness{0.25};
        double suspicionOfGlorySeekers{0.80};
        double aerialDamageThreshold{180.0};
        std::uint32_t flankStaggerThreshold{5};
        std::uint32_t potionsBurnedThreshold{4};
        std::uint32_t ambushThreshold{2};
        std::array<double, 4> slotWorthinessMinimums{35.0, 45.0, 58.0, 70.0};

        std::string pluginName{"TrueBloodDovahkiin.esl"};
        std::uint32_t dragonbornActorBaseLocalId{0x000800};
        std::uint32_t broadsheetBookLocalId{0x000801};
        std::uint32_t trackersLedgerBookLocalId{0x000802};
        std::uint32_t companyFactionLocalId{0x000803};
        std::uint32_t sandboxPackageLocalId{0x000804};
        std::uint32_t travelPackageLocalId{0x000805};
        std::uint32_t holdPositionPackageLocalId{0x000806};
        std::uint32_t followPackageLocalId{0x000807};
        std::uint32_t candidateVanguardLocalId{0x000810};
        std::uint32_t candidateRangedLocalId{0x000811};
        std::uint32_t candidateHealerLocalId{0x000812};
        std::uint32_t candidateScoutLocalId{0x000813};
        std::uint32_t rumorQuestLocalId{0x000820};
        std::uint32_t innRumorInfoLocalId{0x000823};
        std::uint32_t traumaSpellLocalId{0x000832};

        void ResetDefaults() noexcept;
        bool LoadFromIni(const std::filesystem::path& a_path) noexcept;
        bool SaveToIni(const std::filesystem::path& a_path) const noexcept;
        bool LoadProfileJson(const std::filesystem::path& a_path) noexcept;
    };
} // namespace TrueBlood::Core
