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
        [[nodiscard]] std::uint32_t InnRumorInfoFormId() const noexcept { return _innRumorInfoFormId; }
        [[nodiscard]] RE::SpellItem* TraumaSpell() const noexcept { return _traumaSpell; }

        [[nodiscard]] static RE::TESObjectREFR* LookupLandmarkRef(std::uint32_t a_formId);
        [[nodiscard]] static RE::TESShout* LookupVanillaShout(Core::ShoutId a_shout);
        [[nodiscard]] static RE::BGSOutfit* LookupVanillaOutfit(Core::ArmorTier a_tier);
        [[nodiscard]] static RE::TESNPC* LookupMirmulnirBase();
        [[nodiscard]] static RE::TESEffectShader* LookupDragonPowerAbsorbShader();
        [[nodiscard]] static RE::TESObjectCONT* LookupFallenMemorialChestBase();
        [[nodiscard]] static RE::TESFaction* LookupVanillaCurrentFollowerFaction();
        [[nodiscard]] static RE::TESGlobal* LookupGameDaysPassedGlobal();
        [[nodiscard]] static RE::TESObjectREFR* LookupSkuldafnMarker();
        [[nodiscard]] static RE::TESObjectREFR* LookupSovngardeMarker();
        [[nodiscard]] static RE::TESEffectShader* LookupGhostEffectShader();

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
        std::uint32_t _innRumorInfoFormId{0u};
        RE::SpellItem* _traumaSpell{nullptr};
    };
} // namespace TrueBlood::Engine
