#include "Engine/PluginForms.hpp"

namespace TrueBlood::Engine
{
    PluginForms& PluginForms::Get()
    {
        static PluginForms instance;
        return instance;
    }

    void PluginForms::Reset() noexcept
    {
        _pluginLoaded = false;
        _dragonbornBase = nullptr;
        _companyFaction = nullptr;
        _dispatchBook = nullptr;
        _ledgerBook = nullptr;
        _sandboxPackage = nullptr;
        _travelPackage = nullptr;
        _holdPositionPackage = nullptr;
        _followPackage = nullptr;
        _candidateVanguard = nullptr;
        _candidateRanged = nullptr;
        _candidateHealer = nullptr;
        _candidateScout = nullptr;
        _rumorQuest = nullptr;
        _innRumorInfoFormId = 0u;
        _traumaSpell = nullptr;
    }

    bool PluginForms::ResolveAll(const Core::RuntimeConfig& a_config)
    {
        Reset();

        auto* handler = RE::TESDataHandler::GetSingleton();
        if (!handler || a_config.pluginName.empty())
        {
            return false;
        }

        const auto* file = handler->LookupLoadedLightModByName(a_config.pluginName);
        if (!file)
        {
            file = handler->LookupLoadedModByName(a_config.pluginName);
        }
        if (!file)
        {
            logger::info("[TrueBlood::Forms] Thin plugin '{}' is not loaded.", a_config.pluginName);
            return false;
        }

        _pluginLoaded = true;
        _dragonbornBase = handler->LookupForm<RE::TESNPC>(a_config.dragonbornActorBaseLocalId, a_config.pluginName);
        _companyFaction = handler->LookupForm<RE::TESFaction>(a_config.companyFactionLocalId, a_config.pluginName);
        _dispatchBook = handler->LookupForm<RE::TESObjectBOOK>(a_config.broadsheetBookLocalId, a_config.pluginName);
        _ledgerBook = handler->LookupForm<RE::TESObjectBOOK>(a_config.trackersLedgerBookLocalId, a_config.pluginName);
        _sandboxPackage = handler->LookupForm<RE::TESPackage>(a_config.sandboxPackageLocalId, a_config.pluginName);
        _travelPackage = handler->LookupForm<RE::TESPackage>(a_config.travelPackageLocalId, a_config.pluginName);
        _holdPositionPackage = handler->LookupForm<RE::TESPackage>(a_config.holdPositionPackageLocalId, a_config.pluginName);
        _followPackage = handler->LookupForm<RE::TESPackage>(a_config.followPackageLocalId, a_config.pluginName);
        _candidateVanguard = handler->LookupForm<RE::TESNPC>(a_config.candidateVanguardLocalId, a_config.pluginName);
        _candidateRanged = handler->LookupForm<RE::TESNPC>(a_config.candidateRangedLocalId, a_config.pluginName);
        _candidateHealer = handler->LookupForm<RE::TESNPC>(a_config.candidateHealerLocalId, a_config.pluginName);
        _candidateScout = handler->LookupForm<RE::TESNPC>(a_config.candidateScoutLocalId, a_config.pluginName);
        _rumorQuest = handler->LookupForm<RE::TESQuest>(a_config.rumorQuestLocalId, a_config.pluginName);
        _innRumorInfoFormId = handler->LookupFormID(a_config.innRumorInfoLocalId, a_config.pluginName);
        _traumaSpell = handler->LookupForm<RE::SpellItem>(a_config.traumaSpellLocalId, a_config.pluginName);

        logger::info("[TrueBlood::Forms] Resolved '{}' (DB={:#x}, Fact={:#x}, TravelPkg={:#x}, HoldPkg={:#x}, Dispatch={:#x}, Ledger={:#x}, InnInfo={:#x}, Trauma={:#x}).",
                     a_config.pluginName,
                     _dragonbornBase ? _dragonbornBase->GetFormID() : 0u,
                     _companyFaction ? _companyFaction->GetFormID() : 0u,
                     _travelPackage ? _travelPackage->GetFormID() : 0u,
                     _holdPositionPackage ? _holdPositionPackage->GetFormID() : 0u,
                     _dispatchBook ? _dispatchBook->GetFormID() : 0u,
                     _ledgerBook ? _ledgerBook->GetFormID() : 0u,
                     _innRumorInfoFormId,
                     _traumaSpell ? _traumaSpell->GetFormID() : 0u);
        return true;
    }

    RE::TESObjectREFR* PluginForms::LookupLandmarkRef(std::uint32_t a_formId)
    {
        if (a_formId == 0u)
        {
            return nullptr;
        }
        return RE::TESForm::LookupByID<RE::TESObjectREFR>(a_formId);
    }

    RE::TESShout* PluginForms::LookupVanillaShout(Core::ShoutId a_shout)
    {
        RE::FormID id = 0u;
        switch (a_shout)
        {
        case Core::ShoutId::UnrelentingForce:
            id = 0x00013E07u;
            break;
        case Core::ShoutId::WhirlwindSprint:
            id = 0x0002F7BAu;
            break;
        case Core::ShoutId::FireBreath:
            id = 0x0003F9EAu;
            break;
        case Core::ShoutId::BecomeEthereal:
            id = 0x00032920u;
            break;
        case Core::ShoutId::ClearSkies:
            id = 0x0003CD34u;
            break;
        case Core::ShoutId::Dragonrend:
            id = 0x00044250u;
            break;
        case Core::ShoutId::CallDragon:
            id = 0x00046B8Cu;
            break;
        }
        return id ? RE::TESForm::LookupByID<RE::TESShout>(id) : nullptr;
    }

    RE::BGSOutfit* PluginForms::LookupVanillaOutfit(Core::ArmorTier a_tier)
    {
        RE::FormID id = 0x00037C52u; // ArmorStuddedSimpleOutfit
        switch (a_tier)
        {
        case Core::ArmorTier::SteelPlate:
            id = 0x000579A3u; // ArmorSteelPlateNoHelmetOutfit
            break;
        case Core::ArmorTier::NordicCarved:
            id = 0x00057A1Fu; // ArmorEbonyNoHelmetOutfit (high-tier Skyrim.esm heavy vanguard)
            break;
        case Core::ArmorTier::Dragonbone:
            id = 0x000B1FB8u; // ArmorDragonplateAllOutfit
            break;
        default:
            break;
        }
        return RE::TESForm::LookupByID<RE::BGSOutfit>(id);
    }

    RE::TESNPC* PluginForms::LookupMirmulnirBase()
    {
        return RE::TESForm::LookupByID<RE::TESNPC>(0x0001CA05u); // MQ104Dragon
    }

    RE::TESEffectShader* PluginForms::LookupDragonPowerAbsorbShader()
    {
        return RE::TESForm::LookupByID<RE::TESEffectShader>(0x000280C0u); // DragonPowerAbsorbFXS
    }

    RE::TESObjectCONT* PluginForms::LookupFallenMemorialChestBase()
    {
        return RE::TESForm::LookupByID<RE::TESObjectCONT>(0x0009AF19u); // PersonalChestSmall
    }

    RE::TESFaction* PluginForms::LookupVanillaCurrentFollowerFaction()
    {
        return RE::TESForm::LookupByID<RE::TESFaction>(0x0005C84Eu); // CurrentFollowerFaction
    }

    RE::TESGlobal* PluginForms::LookupGameDaysPassedGlobal()
    {
        return RE::TESForm::LookupByID<RE::TESGlobal>(0x00000039u); // GameDaysPassed
    }

    RE::TESObjectREFR* PluginForms::LookupSkuldafnMarker()
    {
        return RE::TESForm::LookupByID<RE::TESObjectREFR>(0x000B2985u);
    }

    RE::TESObjectREFR* PluginForms::LookupSovngardeMarker()
    {
        return RE::TESForm::LookupByID<RE::TESObjectREFR>(0x0001EA69u);
    }

    RE::TESEffectShader* PluginForms::LookupGhostEffectShader()
    {
        return RE::TESForm::LookupByID<RE::TESEffectShader>(0x0003B6CBu);
    }
} // namespace TrueBlood::Engine
