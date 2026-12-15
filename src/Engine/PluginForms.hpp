#pragma once

#include "Core/Config.hpp"
#include "Core/Types.hpp"
#include "PCH.h"

#include <cstdint>

namespace TrueBlood::Engine
{
    class PluginForms
    {
    public:
        static PluginForms& Get();

        bool ResolveAll(const Core::RuntimeConfig& a_config);
        void Reset() noexcept;

        [[nodiscard]] bool IsPluginLoaded() const noexcept { return _pluginLoaded; }

        [[nodiscard]] RE::TESNPC* DragonbornBase() const noexcept { return _dragonbornBase; }
        [[nodiscard]] RE::TESFaction* CompanyFaction() const noexcept { return _companyFaction; }
        [[nodiscard]] RE::TESObjectBOOK* DispatchBook() const noexcept { return _dispatchBook; }
        [[nodiscard]] RE::TESObjectBOOK* LedgerBook() const noexcept { return _ledgerBook; }

        [[nodiscard]] RE::TESPackage* SandboxPackage() const noexcept { return _sandboxPackage; }
        [[nodiscard]] RE::TESPackage* TravelPackage() const noexcept { return _travelPackage; }
        [[nodiscard]] RE::TESPackage* HoldPositionPackage() const noexcept { return _holdPositionPackage; }
        [[nodiscard]] RE::TESPackage* FollowPackage() const noexcept { return _followPackage; }

        [[nodiscard]] RE::TESNPC* CandidateVanguard() const noexcept { return _candidateVanguard; }
        [[nodiscard]] RE::TESNPC* CandidateRanged() const noexcept { return _candidateRanged; }
        [[nodiscard]] RE::TESNPC* CandidateHealer() const noexcept { return _candidateHealer; }
        [[nodiscard]] RE::TESNPC* CandidateScout() const noexcept { return _candidateScout; }
        [[nodiscard]] RE::TESQuest* RumorQuest() const noexcept { return _rumorQuest; }
        [[nodiscard]] RE::TESQuest* DbDialogQuest() const noexcept { return _dbDialogQuest; }
        [[nodiscard]] std::uint32_t InnRumorInfoFormId() const noexcept { return _innRumorInfoFormId; }
        [[nodiscard]] std::uint32_t DbHelloInfoFormId() const noexcept { return _dbHelloInfoFormId; }
        [[nodiscard]] std::uint32_t DbStatusInfoFormId() const noexcept { return _dbStatusInfoFormId; }
        [[nodiscard]] std::uint32_t DbIntelInfoFormId() const noexcept { return _dbIntelInfoFormId; }
        [[nodiscard]] std::uint32_t DbJoinInfoFormId() const noexcept { return _dbJoinInfoFormId; }
        [[nodiscard]] std::uint32_t DbPollInfoFormId() const noexcept { return _dbPollInfoFormId; }
        [[nodiscard]] std::uint32_t DbOrderInfoFormId() const noexcept { return _dbOrderInfoFormId; }
        [[nodiscard]] std::uint32_t DbRoutineInfoFormId() const noexcept { return _dbRoutineInfoFormId; }
        [[nodiscard]] std::uint32_t DbFactionInfoFormId() const noexcept { return _dbFactionInfoFormId; }
        [[nodiscard]] RE::SpellItem* TraumaSpell() const noexcept { return _traumaSpell; }

        [[nodiscard]] static RE::TESObjectREFR* LookupLandmarkRef(std::uint32_t a_formId);
        [[nodiscard]] static RE::TESShout* LookupVanillaShout(Core::ShoutId a_shout);
        [[nodiscard]] static RE::BGSOutfit* LookupVanillaOutfit(Core::ArmorTier a_tier);
        [[nodiscard]] static RE::TESNPC* LookupMirmulnirBase();
        [[nodiscard]] static RE::TESEffectShader* LookupDragonPowerAbsorbShader();
        [[nodiscard]] static RE::TESObjectCONT* LookupFallenMemorialChestBase();
        [[nodiscard]] static RE::TESFaction* LookupVanillaCurrentFollowerFaction();
        [[nodiscard]] static RE::TESFaction* LookupMQKillDragonFaction();
        [[nodiscard]] static RE::TESFaction* LookupMQNoDragonAbsorbFaction();
        [[nodiscard]] static RE::TESGlobal* LookupGameDaysPassedGlobal();
        [[nodiscard]] static RE::TESEffectShader* LookupGhostEffectShader();
        [[nodiscard]] static RE::TESBoundObject* LookupGoldCoin();
        [[nodiscard]] static RE::TESBoundObject* LookupDragonBone();
        [[nodiscard]] static RE::TESBoundObject* LookupDragonScale();
        [[nodiscard]] static RE::TESBoundObject* LookupRestoreHealthPotion();
        [[nodiscard]] static RE::TESBoundObject* LookupRestoreStaminaPotion();
        [[nodiscard]] static RE::TESBoundObject* LookupVigorousHealthPotion();
        [[nodiscard]] static RE::TESBoundObject* LookupResistFirePotion();
        [[nodiscard]] static RE::TESBoundObject* LookupDamageHealthPoison();
        [[nodiscard]] static RE::TESBoundObject* LookupVirulentPoison();
        [[nodiscard]] static RE::TESBoundObject* LookupVenisonStew();
        [[nodiscard]] static RE::TESBoundObject* LookupSalmonSteak();
        [[nodiscard]] static RE::TESBoundObject* LookupNordMead();
        [[nodiscard]] static RE::TESBoundObject* LookupRawVenison();
        [[nodiscard]] static RE::TESBoundObject* LookupSalmonMeat();
        [[nodiscard]] static RE::TESBoundObject* LookupAbeceanLongfin();
        [[nodiscard]] static RE::TESBoundObject* LookupCyrodilicSpadetail();
        [[nodiscard]] static RE::TESBoundObject* LookupHistcarp();
        [[nodiscard]] static RE::BGSKeyword* LookupCookpotKeyword();
        [[nodiscard]] static RE::BGSKeyword* LookupSmithingForgeKeyword();
        [[nodiscard]] static RE::TESBoundObject* LookupTorch();
        [[nodiscard]] static RE::TESBoundObject* LookupRewardItem(std::uint32_t a_formId);
        [[nodiscard]] static RE::TESObjectSTAT* LookupMapMarkerStat();
        [[nodiscard]] static RE::TESFurniture* LookupCampBedrollBase();
        [[nodiscard]] static RE::TESBoundObject* LookupCampfireBase();

    private:
        PluginForms() = default;

        bool _pluginLoaded{false};
        RE::TESNPC* _dragonbornBase{nullptr};
        RE::TESFaction* _companyFaction{nullptr};
        RE::TESObjectBOOK* _dispatchBook{nullptr};
        RE::TESObjectBOOK* _ledgerBook{nullptr};
        RE::TESPackage* _sandboxPackage{nullptr};
        RE::TESPackage* _travelPackage{nullptr};
        RE::TESPackage* _holdPositionPackage{nullptr};
        RE::TESPackage* _followPackage{nullptr};
        RE::TESNPC* _candidateVanguard{nullptr};
        RE::TESNPC* _candidateRanged{nullptr};
        RE::TESNPC* _candidateHealer{nullptr};
        RE::TESNPC* _candidateScout{nullptr};
        RE::TESQuest* _rumorQuest{nullptr};
        RE::TESQuest* _dbDialogQuest{nullptr};
        std::uint32_t _innRumorInfoFormId{0u};
        std::uint32_t _dbHelloInfoFormId{0u};
        std::uint32_t _dbStatusInfoFormId{0u};
        std::uint32_t _dbIntelInfoFormId{0u};
        std::uint32_t _dbJoinInfoFormId{0u};
        std::uint32_t _dbPollInfoFormId{0u};
        std::uint32_t _dbOrderInfoFormId{0u};
        std::uint32_t _dbRoutineInfoFormId{0u};
        std::uint32_t _dbFactionInfoFormId{0u};
        RE::SpellItem* _traumaSpell{nullptr};
    };
} // namespace TrueBlood::Engine
