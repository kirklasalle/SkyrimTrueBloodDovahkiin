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
        _dbDialogQuest = nullptr;
        _innRumorInfoFormId = 0u;
        _dbHelloInfoFormId = 0u;
        _dbStatusInfoFormId = 0u;
        _dbIntelInfoFormId = 0u;
        _dbJoinInfoFormId = 0u;
        _dbPollInfoFormId = 0u;
        _dbOrderInfoFormId = 0u;
        _dbRoutineInfoFormId = 0u;
        _dbFactionInfoFormId = 0u;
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
        _dbDialogQuest = handler->LookupForm<RE::TESQuest>(a_config.dbDialogQuestLocalId, a_config.pluginName);
        _innRumorInfoFormId = handler->LookupFormID(a_config.innRumorInfoLocalId, a_config.pluginName);
        _dbHelloInfoFormId = handler->LookupFormID(a_config.dbHelloInfoLocalId, a_config.pluginName);
        _dbStatusInfoFormId = handler->LookupFormID(a_config.dbStatusInfoLocalId, a_config.pluginName);
        _dbIntelInfoFormId = handler->LookupFormID(a_config.dbIntelInfoLocalId, a_config.pluginName);
        _dbJoinInfoFormId = handler->LookupFormID(a_config.dbJoinInfoLocalId, a_config.pluginName);
        _dbPollInfoFormId = handler->LookupFormID(a_config.dbPollInfoLocalId, a_config.pluginName);
        _dbOrderInfoFormId = handler->LookupFormID(a_config.dbOrderInfoLocalId, a_config.pluginName);
        _dbRoutineInfoFormId = handler->LookupFormID(a_config.dbRoutineInfoLocalId, a_config.pluginName);
        _dbFactionInfoFormId = handler->LookupFormID(a_config.dbFactionInfoLocalId, a_config.pluginName);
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

    RE::TESFaction* PluginForms::LookupMQKillDragonFaction()
    {
        return RE::TESForm::LookupByID<RE::TESFaction>(0x00035D62u); // MQKillDragonFaction
    }

    RE::TESFaction* PluginForms::LookupMQNoDragonAbsorbFaction()
    {
        return RE::TESForm::LookupByID<RE::TESFaction>(0x0007A0DFu); // MQNoDragonAbsorb
    }

    RE::TESGlobal* PluginForms::LookupGameDaysPassedGlobal()
    {
        return RE::TESForm::LookupByID<RE::TESGlobal>(0x00000039u); // GameDaysPassed
    }

    RE::TESEffectShader* PluginForms::LookupGhostEffectShader()
    {
        return RE::TESForm::LookupByID<RE::TESEffectShader>(0x0003B6CBu);
    }

    RE::TESBoundObject* PluginForms::LookupGoldCoin()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x0000000Fu); // Gold001
    }

    RE::TESBoundObject* PluginForms::LookupDragonBone()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x0003ADA4u); // DragonBone
    }

    RE::TESBoundObject* PluginForms::LookupDragonScale()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x0003ADA3u); // DragonScales
    }

    RE::TESBoundObject* PluginForms::LookupRestoreHealthPotion()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x0003EADEu); // RestoreHealth02
    }

    RE::TESBoundObject* PluginForms::LookupRestoreStaminaPotion()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x0003EAEBu); // RestoreStamina02
    }

    RE::TESBoundObject* PluginForms::LookupVigorousHealthPotion()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x0003EAE3u);
    }

    RE::TESBoundObject* PluginForms::LookupResistFirePotion()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x00039B4Bu);
    }

    RE::TESBoundObject* PluginForms::LookupDamageHealthPoison()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x00073F31u);
    }

    RE::TESBoundObject* PluginForms::LookupVirulentPoison()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x00073F33u);
    }

    RE::TESBoundObject* PluginForms::LookupVenisonStew()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x000F431Du);
    }

    RE::TESBoundObject* PluginForms::LookupSalmonSteak()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x00064B3Bu);
    }

    RE::TESBoundObject* PluginForms::LookupNordMead()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x00034C5Du);
    }

    RE::TESBoundObject* PluginForms::LookupRawVenison()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x000669A2u);
    }

    RE::TESBoundObject* PluginForms::LookupSalmonMeat()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x00065C9Fu);
    }

    RE::TESBoundObject* PluginForms::LookupAbeceanLongfin()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x00106E1Bu);
    }

    RE::TESBoundObject* PluginForms::LookupCyrodilicSpadetail()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x00106E19u);
    }

    RE::TESBoundObject* PluginForms::LookupHistcarp()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x00106E18u);
    }

    RE::BGSKeyword* PluginForms::LookupCookpotKeyword()
    {
        return RE::TESForm::LookupByID<RE::BGSKeyword>(0x000A5CB3u);
    }

    RE::BGSKeyword* PluginForms::LookupSmithingForgeKeyword()
    {
        return RE::TESForm::LookupByID<RE::BGSKeyword>(0x00088105u);
    }

    RE::TESBoundObject* PluginForms::LookupTorch()
    {
        return RE::TESForm::LookupByID<RE::TESBoundObject>(0x0001D4ECu);
    }

    RE::TESBoundObject* PluginForms::LookupRewardItem(std::uint32_t a_formId)
    {
        return a_formId ? RE::TESForm::LookupByID<RE::TESBoundObject>(a_formId) : nullptr;
    }

    RE::TESObjectSTAT* PluginForms::LookupMapMarkerStat()
    {
        return RE::TESForm::LookupByID<RE::TESObjectSTAT>(0x00000010u);
    }

    RE::TESFurniture* PluginForms::LookupCampBedrollBase()
    {
        static RE::TESFurniture* cached = nullptr;
        static bool searched = false;
        if (searched)
        {
            return cached;
        }
        searched = true;

        auto containsCI = [](const char* a_hay, const char* a_needle) -> bool {
            if (!a_hay || !a_needle)
            {
                return false;
            }
            const std::string_view hay{a_hay};
            const std::string_view ndl{a_needle};
            if (ndl.empty() || hay.size() < ndl.size())
            {
                return false;
            }
            for (std::size_t i = 0; i + ndl.size() <= hay.size(); ++i)
            {
                bool match = true;
                for (std::size_t j = 0; j < ndl.size(); ++j)
                {
                    if (std::tolower(static_cast<unsigned char>(hay[i + j])) !=
                        std::tolower(static_cast<unsigned char>(ndl[j])))
                    {
                        match = false;
                        break;
                    }
                }
                if (match)
                {
                    return true;
                }
            }
            return false;
        };

        if (auto* dh = RE::TESDataHandler::GetSingleton())
        {
            for (auto* furn : dh->GetFormArray<RE::TESFurniture>())
            {
                if (!furn || !furn->furnFlags.any(RE::TESFurniture::ActiveMarker::kCanSleep))
                {
                    continue;
                }
                const char* edid = furn->GetFormEditorID();
                if (edid && containsCI(edid, "bedroll") && !containsCI(edid, "owned"))
                {
                    cached = furn;
                    break;
                }
            }
        }
        return cached;
    }

    RE::TESBoundObject* PluginForms::LookupCampfireBase()
    {
        static RE::TESBoundObject* cached = nullptr;
        static bool searched = false;
        if (searched)
        {
            return cached;
        }
        searched = true;

        if (auto* direct = RE::TESForm::LookupByEditorID<RE::TESBoundObject>("Campfire01LandBurning"))
        {
            cached = direct;
            return cached;
        }

        if (auto* dh = RE::TESDataHandler::GetSingleton())
        {
            for (auto* light : dh->GetFormArray<RE::TESObjectLIGH>())
            {
                if (!light)
                {
                    continue;
                }
                const char* edid = light->GetFormEditorID();
                if (edid &&
                    (std::string_view{edid}.find("Campfire") != std::string_view::npos ||
                     std::string_view{edid}.find("FireLight") != std::string_view::npos))
                {
                    cached = light;
                    break;
                }
            }
            if (!cached)
            {
                if (auto* cookKw = LookupCookpotKeyword())
                {
                    for (auto* furn : dh->GetFormArray<RE::TESFurniture>())
                    {
                        if (furn && furn->HasKeyword(cookKw))
                        {
                            cached = furn;
                            break;
                        }
                    }
                }
            }
        }
        return cached;
    }
} // namespace TrueBlood::Engine
