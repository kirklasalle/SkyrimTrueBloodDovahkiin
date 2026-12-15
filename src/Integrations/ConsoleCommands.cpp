#include "Integrations/ConsoleCommands.hpp"

#include "Core/Types.hpp"
#include "Engine/AiMasteryBridge.hpp"
#include "Engine/AppearanceManager.hpp"
#include "Engine/RuntimeDriver.hpp"
#include "Integrations/ConfigPanel.hpp"
#include "Integrations/TrueGazeBridge.hpp"
#include "PCH.h"
#include "TrueBloodVersion.h"

#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>

namespace TrueBlood::Integrations
{
    namespace
    {
        bool g_installed = false;
        RE::FxDelegateHandler::CallbackFn* g_originalExecute{nullptr};
        RE::FxDelegateHandler::CallbackFn* g_originalExecuteCommand{nullptr};

        void ConsolePrint(const char* a_fmt, ...) noexcept
        {
            va_list args1;
            va_start(args1, a_fmt);
            va_list args2;
            va_copy(args2, args1);
            const int len = std::vsnprintf(nullptr, 0, a_fmt, args1);
            va_end(args1);
            if (len < 0)
            {
                va_end(args2);
                return;
            }
            std::string buf(static_cast<std::size_t>(len), '\0');
            std::vsnprintf(buf.data(), buf.size() + 1u, a_fmt, args2);
            va_end(args2);

            if (auto* console = RE::ConsoleLog::GetSingleton())
            {
                console->Print("%s", buf.c_str());
            }
            logger::info("[TrueBlood::Console] {}", buf);
        }

        void PrintMultiline(const std::string& a_text) noexcept
        {
            std::istringstream iss(a_text);
            std::string line;
            while (std::getline(iss, line))
            {
                ConsolePrint("%s", line.c_str());
            }
        }

        void CmdHelp(RE::TESObjectREFR*, const char*)
        {
            ConsolePrint("=== True Blood Dovahkiin v%s Commands ===", TRUEBLOOD_VERSION_STRING);
            ConsolePrint("  tbdhelp              List TrueBlood diagnostic commands");
            ConsolePrint("  tbdstatus            Show DM clock, node, pacing, Dragonborn & threat");
            ConsolePrint("  tbdai                Inspect live AIProcess/Package/LinkedRef/Seam");
            ConsolePrint("  tbdroster            Show 0->4 follower roster & telemetry deficits");
            ConsolePrint("  tbddispatch          Print latest Dovahkiin Dispatch broadsheet");
            ConsolePrint("  tbdledger            Print Tracker's Ledger & Hall of the Fallen");
            ConsolePrint("  tbdadvance [hours]   Advance DM clock by N hours (default 24h)");
            ConsolePrint("  tbdfallback          Test Dragonborn Heroic Retreat / Alduin Escalation");
            ConsolePrint("  tbdspawn             Ensure physical Nord Dragonborn is placed & packaged");
            ConsolePrint("  tbdgoto              Move player near the physical Nord Dragonborn");
            ConsolePrint("  tbdgivebooks         Grant The Dovahkiin Dispatch & Tracker's Ledger");
            ConsolePrint("  tbdwatchtower        Trigger live Western Watchtower Mirmulnir battle");
            ConsolePrint("  tbdwordwall          Test Word Wall suppression & scouting ledger entry");
            ConsolePrint("  tbdreport            Report charted Word Walls & dragons to Dragonborn");
            ConsolePrint("  tbdrumors [hold]     Request a live Hold-scoped Tavern Rumor");
            ConsolePrint("  tbdapply [role]      Apply for open Dragonborn slot (vanguard/ranged/healer/scout)");
            ConsolePrint("  tbdrecruit           Evaluate autonomous 0->4 NPC rival recruitment");
            ConsolePrint("  tbdbleedout          Test Stage 1 mortal Follower Bleedout entry");
            ConsolePrint("  tbdrescue            Test bleedout rescue + Battlefield Trauma debuff");
            ConsolePrint("  tbdlineage           Test Lineage Mode memorial chest, clock advance & RaceMenu");
            ConsolePrint("  tbdmenu              Open native in-game DM Configuration Panel (hotkey Ctrl+F8)");
            ConsolePrint("  tbdaftermath         Show cleared aftermath keys & applied dungeon cells");
            ConsolePrint("  tbdskuldafn          Board Odahviing for Skuldafn if Earned Passage unlocked");
            ConsolePrint("  tbdclimax [node]     Jump campaign to node 12/13/14 for climax testing");
            ConsolePrint("  tbdadopt             Reconcile/inspect mid-save adoption on current save");
            ConsolePrint("  tbdorder <mode>      Issue tactical squad order (follow/hold/flank/rally)");
            ConsolePrint("  tbdsculpt            Open RaceSexMenu builder to permanently sculpt Hrolfrik");
            ConsolePrint("  tbdsaveappearance    Save current player look permanently to Hrolfrik");
            ConsolePrint("  tbdresetappearance   Clear saved custom Dragonborn appearance preset");
            ConsolePrint("  tbdstrategy          Show Hrolfrik's autonomous gold, loot & strategic goal");
            ConsolePrint("  tbdpoll [quest]      Poll Shield-Company followers on a sidequest detour");
            ConsolePrint("  tbdwatch [mode]      Fly-on-the-Wall habits & routine (auto/fish/hunt/alchemy/cook/sleep/quest/on/off)");
            ConsolePrint("  tbdfaction [choice]  Inspect or advise guild & war stance (companions/dawnguard/college/vigilant/neutral/imperial/stormcloak)");
            ConsolePrint("  tbdrewards           Show follower service days, plot artifacts, camping & sighting pin");
            ConsolePrint("  tbduninstall         Prepare clean save & restore vanilla MQ for safe uninstall");
        }

        void CmdStatus(RE::TESObjectREFR*, const char*)
        {
            const auto cfg = Engine::RuntimeDriver::Get().GetConfigCopy();
            const auto st = Engine::RuntimeDriver::Get().SnapshotPersistentState();
            ConsolePrint("=== TrueBlood DM Status (v%s) ===", TRUEBLOOD_VERSION_STRING);
            ConsolePrint("  Enabled=%s | Pacing=%s | Mortality=%s | Vulnerability=%s",
                         cfg.enabled ? "ON" : "OFF",
                         std::string{Core::ToString(cfg.pacingMode)}.c_str(),
                         std::string{Core::ToString(cfg.mortalityMode)}.c_str(),
                         std::string{Core::ToString(cfg.vulnerabilityMode)}.c_str());
            ConsolePrint("  Day=%.2f | HelgenExited=%s | NodeIdx=%u | Watchtower=%s/%s",
                         st.clock.gameDaysPassed,
                         st.helgenExited ? "YES" : "NO",
                         st.currentNodeIndex,
                         st.watchtowerTriggered ? "Triggered" : "Pending",
                         st.watchtowerCompleted ? "Done" : "Open");
            ConsolePrint("  Dragonborn='%s' Lv.%u | Kit=%s | Souls=%u | Status=%s",
                         st.dragonborn.name.c_str(),
                         st.dragonborn.level,
                         std::string{Core::ToString(st.dragonborn.armorTier)}.c_str(),
                         st.dragonborn.dragonSoulsStored,
                         std::string{Core::ToString(st.dragonborn.status)}.c_str());
            ConsolePrint("  AlduinThreat=%.1f%% (Crisis=%s) | Roster=%u/4 | Fallen=%zu",
                         st.alduinThreat.threatPercent,
                         st.alduinThreat.worldCrisisActive ? "YES" : "NO",
                         st.maxUnlockedSlots,
                         st.hallOfTheFallen.size());
            ConsolePrint("  SoulsRedirected=%u | WordsSuppressed=%u | Gate=%s | CW=%s | Mirmulnir=0x%08X",
                         st.soulsRedirectedCount,
                         st.wordsSuppressedCount,
                         st.whiterunGateUnlocked ? "Open" : "Guarded",
                         st.civilWarGateLifted ? "Ready" : "Pending",
                         st.mirmulnirRefFormId);
            ConsolePrint("  Adoption=%s | UninstallPrepared=%s | SilencedWalls=%zu | TrueGaze=%s",
                         std::string{Core::ToString(st.adoptionKind)}.c_str(),
                         st.uninstallPrepared ? "YES" : "NO",
                         st.silencedWordWallRefIds.size(),
                         TrueGazeBridge::Get().VersionString().c_str());
        }

        void CmdAi(RE::TESObjectREFR* a_selectedRef, const char*)
        {
            RE::Actor* target = a_selectedRef ? a_selectedRef->As<RE::Actor>() : nullptr;
            if (!target)
            {
                const auto dbId = Engine::RuntimeDriver::Get().DragonbornFormId();
                if (dbId != 0)
                {
                    target = RE::TESForm::LookupByID<RE::Actor>(dbId);
                }
            }
            if (!target)
            {
                target = RE::PlayerCharacter::GetSingleton();
            }
            const auto snap = Engine::AiMasteryBridge::Get().InspectActorAI(target);
            const auto st = Engine::RuntimeDriver::Get().SnapshotPersistentState();
            const auto seam = Engine::RuntimeDriver::Get().SnapshotSeamTelemetry();
            const double dist = Engine::RuntimeDriver::Get().LastDistanceToDragonborn();
            if (!snap.valid)
            {
                ConsolePrint("TrueBlood AI: No valid actor target.");
                return;
            }
            const char* tierName = (st.simulationTier == Core::SimulationTier::Micro)
                                       ? "Micro"
                                       : (st.simulationTier == Core::SimulationTier::SeamHandoff
                                              ? "SeamHandoff"
                                              : "Macro");
            ConsolePrint("=== Skyrim AI Mastery Telemetry (%s, 0x%08X) ===",
                         snap.name.c_str(), snap.formId);
            ConsolePrint("  AIProcess=%s | Package=0x%08X | LinkedRef=0x%08X | CombatStyle=0x%08X",
                         snap.processLevel.c_str(),
                         snap.currentPackageFormId,
                         snap.linkedRefFormId,
                         snap.combatStyleFormId);
            ConsolePrint("  InCombat=%s | Bleedout=%s | StuckFlag=%s | Tier=%s (dist=%.0f)",
                         snap.inCombat ? "YES" : "NO",
                         snap.bleedingOut ? "YES" : "NO",
                         snap.stuckFlagged ? "YES" : "NO",
                         tierName,
                         dist);
            ConsolePrint("  AIDATA: Aggression=%u | Confidence=%u | Assistance=%u",
                         snap.aggression, snap.confidence, snap.assistance);
            ConsolePrint("  SeamTransitions: M->S=%u | S->u=%u | u->S=%u | S->M=%u | BlockedTP=%u",
                         seam.macroToSeamCount, seam.seamToMicroCount,
                         seam.microToSeamCount, seam.seamToMacroCount,
                         seam.blockedTeleportCount);
        }

        void CmdRoster(RE::TESObjectREFR*, const char*)
        {
            const auto st = Engine::RuntimeDriver::Get().SnapshotPersistentState();
            ConsolePrint("=== TrueBlood 0->4 Company Roster (Unlocked: %u/4) ===",
                         st.maxUnlockedSlots);
            ConsolePrint("  PlayerStanding=%s | Worthiness=%.1f | WatchtowerWitness=%s | FF=%u",
                         std::string{Core::ToString(st.playerStanding)}.c_str(),
                         st.playerWorthinessScore,
                         st.playerBattleWitnessedWatchtower ? "YES" : "NO",
                         st.playerFriendlyFireStrikes);
            for (const auto& slot : st.slots)
            {
                ConsolePrint("  Slot #%u [%s]: %s (%s, Trust=%.1f)",
                             slot.slotIndex + 1,
                             slot.unlocked ? (slot.occupied ? "ACTIVE" : "OPEN") : "LOCKED",
                             slot.occupied ? slot.name.c_str() : "-",
                             std::string{Core::ToString(slot.role)}.c_str(),
                             slot.trust);
            }
            ConsolePrint("  Telemetry: AerialDmg=%.1f | FlankStaggers=%u | Potions=%u | Ambushes=%u",
                         st.telemetry.aerialDamageTaken,
                         st.telemetry.flankStaggers,
                         st.telemetry.potionsBurned,
                         st.telemetry.ambushCount);
        }

        void CmdDispatch(RE::TESObjectREFR*, const char*)
        {
            const auto text = Engine::RuntimeDriver::Get().LatestDispatchOrGenerate();
            PrintMultiline(text);
        }

        void CmdLedger(RE::TESObjectREFR*, const char*)
        {
            const auto text = Engine::RuntimeDriver::Get().FormatTrackersLedger();
            PrintMultiline(text);
        }

        void CmdAdvance(RE::TESObjectREFR*, const char* a_args)
        {
            double hours = 24.0;
            if (a_args && *a_args)
            {
                const double parsed = std::strtod(a_args, nullptr);
                if (parsed > 0.0 && parsed <= 2400.0)
                {
                    hours = parsed;
                }
            }
            Engine::RuntimeDriver::Get().AdvanceDebugHours(hours);
            ConsolePrint("TrueBlood: Advanced DM clock by %.1f hours.", hours);
            CmdStatus(nullptr, nullptr);
        }

        void CmdFallback(RE::TESObjectREFR*, const char*)
        {
            Engine::RuntimeDriver::Get().SimulateDragonbornFall();
            ConsolePrint("TrueBlood: Simulated Dragonborn combat fall.");
            CmdStatus(nullptr, nullptr);
        }

        void CmdSpawn(RE::TESObjectREFR*, const char*)
        {
            const auto fid = Engine::RuntimeDriver::Get().SpawnOrLocateDragonbornNow();
            if (fid != 0u)
            {
                ConsolePrint("TrueBlood: Physical Nord Dragonborn active (RefID=0x%08X).", fid);
            }
            else
            {
                ConsolePrint("TrueBlood: Unable to spawn Dragonborn (verify TrueBloodDovahkiin.esl is active).");
            }
        }

        void CmdGoto(RE::TESObjectREFR*, const char*)
        {
            if (Engine::RuntimeDriver::Get().TeleportPlayerNearDragonborn())
            {
                ConsolePrint("TrueBlood: Moved player beside the Dragonborn.");
            }
            else
            {
                ConsolePrint("TrueBlood: Dragonborn not available yet (verify TrueBloodDovahkiin.esl is active).");
            }
        }

        void CmdGiveBooks(RE::TESObjectREFR*, const char*)
        {
            Engine::RuntimeDriver::Get().GrantStarterBooksNow();
            ConsolePrint("TrueBlood: Granted The Dovahkiin Dispatch & Tracker's Ledger (if missing).");
        }

        void CmdWatchtower(RE::TESObjectREFR*, const char*)
        {
            Engine::RuntimeDriver::Get().TriggerWatchtowerLiveNow();
            ConsolePrint("TrueBlood: Triggered live Western Watchtower battle!");
            CmdStatus(nullptr, nullptr);
        }

        void CmdWordWall(RE::TESObjectREFR*, const char*)
        {
            Engine::RuntimeDriver::Get().OnWordWallSuppressedFromEngine(
                "FUS (Force)", "Bleak Falls Barrow", "Whiterun");
            ConsolePrint("TrueBlood: Simulated mortal Word Wall suppression & charted sighting.");
        }

        void CmdReport(RE::TESObjectREFR*, const char*)
        {
            Engine::RuntimeDriver::Get().ReportFieldIntelNow();
            ConsolePrint("TrueBlood: Reported charted Word Walls / unclaimed dragons to Dragonborn.");
            CmdStatus(nullptr, nullptr);
        }

        void CmdRumors(RE::TESObjectREFR*, const char* a_args)
        {
            const char* hold = (a_args && *a_args) ? a_args : "Whiterun";
            const auto rumor = Engine::RuntimeDriver::Get().RequestTavernRumor(hold);
            ConsolePrint("%s", rumor.c_str());
        }

        void CmdApply(RE::TESObjectREFR*, const char* a_args)
        {
            Core::FollowerRole role = Core::FollowerRole::Vanguard;
            if (a_args && *a_args)
            {
                if (_strnicmp(a_args, "ranged", 6) == 0)
                {
                    role = Core::FollowerRole::Ranged;
                }
                else if (_strnicmp(a_args, "healer", 6) == 0)
                {
                    role = Core::FollowerRole::Healer;
                }
                else if (_strnicmp(a_args, "scout", 5) == 0)
                {
                    role = Core::FollowerRole::Scout;
                }
            }
            if (Engine::RuntimeDriver::Get().ApplyPlayerForSlotNow(role))
            {
                ConsolePrint("TrueBlood: Accepted into the Dragonborn's company as %s!",
                             std::string{Core::ToString(role)}.c_str());
            }
            else
            {
                ConsolePrint("TrueBlood: Application declined (need unlocked slot & sufficient Worthiness).");
            }
            CmdRoster(nullptr, nullptr);
        }

        void CmdRecruit(RE::TESObjectREFR*, const char*)
        {
            Engine::RuntimeDriver::Get().TriggerAutonomousRecruitNow();
            ConsolePrint("TrueBlood: Evaluated autonomous 0->4 NPC rival recruitment.");
            CmdRoster(nullptr, nullptr);
        }

        void CmdBleedout(RE::TESObjectREFR*, const char*)
        {
            Engine::RuntimeDriver::Get().OnPlayerLethalHitObserved();
            ConsolePrint("TrueBlood: Entered mortal Follower Bleedout (awaiting nearby ally/follower rescue).");
        }

        void CmdRescue(RE::TESObjectREFR*, const char*)
        {
            Engine::RuntimeDriver::Get().OnPlayerRescuedNow();
            ConsolePrint("TrueBlood: Rescued from bleedout; Battlefield Trauma applied.");
        }

        void CmdLineage(RE::TESObjectREFR*, const char*)
        {
            Engine::RuntimeDriver::Get().ForceLineageTransitionTestNow();
            ConsolePrint("TrueBlood: Executed Lineage Mode memorial chest + clock skip + RaceSexMenu.");
        }

        void CmdMenu(RE::TESObjectREFR*, const char*)
        {
            ConfigPanel::Get().Open(ConfigPanel::Page::Hub);
            ConsolePrint("TrueBlood: Opening native Configuration Panel (close console to interact).");
        }

        void CmdAftermath(RE::TESObjectREFR*, const char*)
        {
            const auto st = Engine::RuntimeDriver::Get().SnapshotPersistentState();
            ConsolePrint("=== TrueBlood Dungeon Aftermath (%zu keys, %zu applied cells) ===",
                         st.clearedAftermathKeys.size(),
                         st.appliedAftermathCellIds.size());
            for (const auto& k : st.clearedAftermathKeys)
            {
                ConsolePrint("  Cleared Key: %s", k.c_str());
            }
            for (const auto cid : st.appliedAftermathCellIds)
            {
                ConsolePrint("  Applied Cell: 0x%08X", cid);
            }
        }

        void CmdSkuldafn(RE::TESObjectREFR*, const char*)
        {
            const auto st = Engine::RuntimeDriver::Get().SnapshotPersistentState();
            if (Engine::RuntimeDriver::Get().BoardSkuldafnPassageNow())
            {
                ConsolePrint("TrueBlood: Odahviing departs with the company for Skuldafn!");
            }
            else
            {
                ConsolePrint("TrueBlood: Skuldafn passage locked (Standing=%s, Worthiness=%.1f).",
                             std::string{Core::ToString(st.playerStanding)}.c_str(),
                             st.playerWorthinessScore);
            }
        }

        void CmdClimax(RE::TESObjectREFR*, const char* a_args)
        {
            std::uint32_t nodeIdx = 14u;
            if (a_args && *a_args)
            {
                const long parsed = std::strtol(a_args, nullptr, 10);
                if (parsed >= 0 && parsed <= 14)
                {
                    nodeIdx = static_cast<std::uint32_t>(parsed);
                }
            }
            Engine::RuntimeDriver::Get().JumpToNodeNow(nodeIdx);
            ConsolePrint("TrueBlood: Advanced campaign to node %u.", nodeIdx);
            CmdStatus(nullptr, nullptr);
        }

        void CmdAdopt(RE::TESObjectREFR*, const char*)
        {
            const auto res = Engine::RuntimeDriver::Get().PreviewExistingSaveOnPostLoad();
            if (res == Engine::RuntimeDriver::AdoptionResult::NeedsMidSavePrompt)
            {
                ConfigPanel::Get().Open(ConfigPanel::Page::MidSaveAdoptPrompt);
                ConsolePrint("TrueBlood: Existing save detected; close console to review Mid-Save Adoption dialog.");
            }
            else if (res == Engine::RuntimeDriver::AdoptionResult::NeedsPostAlduinPrompt)
            {
                ConfigPanel::Get().Open(ConfigPanel::Page::PostAlduinPrompt);
                ConsolePrint("TrueBlood: Post-Alduin save detected; close console to choose Epilogue option.");
            }
            else
            {
                ConsolePrint("TrueBlood: No new mid-save adoption needed (already active or pre-Helgen exit).");
            }
            CmdStatus(nullptr, nullptr);
        }

        void CmdOrder(RE::TESObjectREFR*, const char* a_args)
        {
            std::string order = "follow";
            if (a_args && *a_args)
            {
                if (_strnicmp(a_args, "hold", 4) == 0)
                {
                    order = "hold";
                }
                else if (_strnicmp(a_args, "flank", 5) == 0)
                {
                    order = "flank";
                }
                else if (_strnicmp(a_args, "rally", 5) == 0)
                {
                    order = "rally";
                }
            }
            Engine::RuntimeDriver::Get().IssuePlayerSquadOrder(order);
            ConsolePrint("TrueBlood: Issued tactical squad order '%s'.", order.c_str());
        }

        void CmdSculpt(RE::TESObjectREFR*, const char*)
        {
            if (Engine::AppearanceManager::Get().BeginSculptSession())
            {
                ConsolePrint("TrueBlood: Opened RaceSexMenu builder. Close menu when done to save Hrolfrik permanently.");
            }
            else
            {
                ConsolePrint("TrueBlood: Could not open RaceSexMenu builder.");
            }
        }

        void CmdSaveAppearance(RE::TESObjectREFR*, const char*)
        {
            if (Engine::AppearanceManager::Get().SaveCurrentPlayerAsDragonborn())
            {
                ConsolePrint("TrueBlood: Saved current player appearance permanently for Hrolfrik.");
            }
            else
            {
                ConsolePrint("TrueBlood: Failed to capture/save appearance.");
            }
        }

        void CmdResetAppearance(RE::TESObjectREFR*, const char*)
        {
            const bool removed = Engine::AppearanceManager::Get().ResetSavedAppearance();
            ConsolePrint(removed ? "TrueBlood: Cleared custom DragonbornAppearance.json."
                                 : "TrueBlood: No saved custom appearance preset existed.");
        }

        void CmdStrategy(RE::TESObjectREFR*, const char*)
        {
            const auto eco = Engine::RuntimeDriver::Get().SnapshotEconomyState();
            const std::string goalStr{Core::ToString(eco.activeGoal)};
            ConsolePrint("=== Hrolfrik Autonomous Agency ===");
            ConsolePrint("  Goal: %s (%s)", goalStr.c_str(), eco.activeGoalReason.c_str());
            ConsolePrint("  Gold: %u | Potions Bought: %u | Gear Upgrades: %u | Inn Stays: %u",
                         eco.goldSeptims,
                         eco.potionsPurchased,
                         eco.gearUpgradesPurchased,
                         eco.innStaysPaid);
            ConsolePrint("  Spoils: %u Dragon Bones, %u Dragon Scales, %u Chests Looted",
                         eco.dragonBonesCollected,
                         eco.dragonScalesCollected,
                         eco.chestsLootedCount);
            if (!eco.activeSidequestTitle.empty())
            {
                ConsolePrint("  Active Sidequest Detour: '%s' (until Day %.1f)",
                             eco.activeSidequestTitle.c_str(),
                             eco.activeSidequestUntilDay);
            }
            if (!eco.questItemsSecured.empty())
            {
                ConsolePrint("  Last Quest Item Secured: %s (total %zu)",
                             eco.questItemsSecured.back().c_str(),
                             eco.questItemsSecured.size());
            }
        }

        void CmdPoll(RE::TESObjectREFR*, const char* a_args)
        {
            auto& drv = Engine::RuntimeDriver::Get();
            std::string title;
            if (a_args && *a_args)
            {
                title = std::string{a_args};
            }
            else
            {
                title = drv.SuggestNextPremierSidequestNow();
            }
            const auto poll = drv.PollCompanySidequestNow(title, std::nullopt);
            ConsolePrint("=== Company Sidequest Poll: '%s' ===", poll.questTitle.c_str());
            ConsolePrint("  Decision: %s (Yes=%u, No=%u)",
                         poll.approved ? "APPROVED (Detour)" : "DEFERRED (Stay on MQ)",
                         poll.yesVotes,
                         poll.noVotes);
            for (const auto& v : poll.votes)
            {
                ConsolePrint("    %s [%s]: %s — %s",
                             v.voterName.c_str(),
                             std::string{Core::ToString(v.role)}.c_str(),
                             v.approve ? "YES" : "NO",
                             v.reason.c_str());
            }
        }

        void CmdWatch(RE::TESObjectREFR*, const char* a_args)
        {
            auto& drv = Engine::RuntimeDriver::Get();
            if (a_args && *a_args)
            {
                if (_stricmp(a_args, "on") == 0 || _stricmp(a_args, "off") == 0)
                {
                    auto cfg = drv.GetConfigCopy();
                    cfg.flyOnTheWallNarration = (_stricmp(a_args, "on") == 0);
                    drv.UpdateConfigLive(cfg);
                    ConsolePrint("TrueBlood: Fly-on-the-Wall HUD narration set to %s.",
                                 cfg.flyOnTheWallNarration ? "ON" : "OFF");
                    return;
                }
                drv.SetDragonbornRoutineOverrideNow(a_args);
                ConsolePrint("TrueBlood: Set Hrolfrik routine guidance to '%s'.", a_args);
                return;
            }
            const auto life = drv.SnapshotLifeState();
            const auto nextPq = drv.SuggestNextPremierSidequestNow();
            ConsolePrint("=== Hrolfrik Fly-on-the-Wall Telemetry ===");
            ConsolePrint("  Activity: %s (Hour %.1f, Override='%s')",
                         std::string{Core::ToString(life.currentActivity)}.c_str(),
                         life.lastGameHour,
                         life.preferredRoutineOverride.empty()
                             ? "Auto"
                             : life.preferredRoutineOverride.c_str());
            ConsolePrint("  Habits: Cooked/Eaten=%u/%u | Potions=%u | Poisons=%u | Fish=%u | Hunted=%u",
                         life.mealsCooked,
                         life.mealsEaten,
                         life.potionsBrewed,
                         life.poisonsBrewed,
                         life.fishCaught,
                         life.gameHunted);
            ConsolePrint("  Guild=%s | War=%s | Readiness=%.0f%% | CouncilPrep=%s",
                         std::string{Core::ToString(life.guildAllegiance)}.c_str(),
                         std::string{Core::ToString(life.civilWarStance)}.c_str(),
                         life.warReadinessPercent,
                         life.councilPrepComplete ? "READY" : "InProgress");
            ConsolePrint("  Premier Sidequests Done=%zu | Next Suggested='%s'",
                         life.completedPremierSidequests.size(),
                         nextPq.c_str());
        }

        void CmdFaction(RE::TESObjectREFR*, const char* a_args)
        {
            auto& drv = Engine::RuntimeDriver::Get();
            if (a_args && *a_args)
            {
                if (_stricmp(a_args, "companions") == 0)
                {
                    drv.SetDragonbornGuildNow(Core::GuildAllegiance::Companions);
                }
                else if (_stricmp(a_args, "dawnguard") == 0)
                {
                    drv.SetDragonbornGuildNow(Core::GuildAllegiance::Dawnguard);
                }
                else if (_stricmp(a_args, "college") == 0)
                {
                    drv.SetDragonbornGuildNow(Core::GuildAllegiance::CollegeOfWinterhold);
                }
                else if (_stricmp(a_args, "vigilant") == 0)
                {
                    drv.SetDragonbornGuildNow(Core::GuildAllegiance::VigilantOfStendarr);
                }
                else if (_stricmp(a_args, "neutral") == 0)
                {
                    drv.SetDragonbornWarStanceNow(Core::CivilWarStance::NeutralMediator);
                }
                else if (_stricmp(a_args, "imperial") == 0)
                {
                    drv.SetDragonbornWarStanceNow(Core::CivilWarStance::ImperialLegion);
                }
                else if (_stricmp(a_args, "stormcloak") == 0)
                {
                    drv.SetDragonbornWarStanceNow(Core::CivilWarStance::Stormcloaks);
                }
            }
            const auto life = drv.SnapshotLifeState();
            ConsolePrint("TrueBlood: Guild='%s' | War/Council='%s' (Readiness %.0f%%)",
                         std::string{Core::ToString(life.guildAllegiance)}.c_str(),
                         std::string{Core::ToString(life.civilWarStance)}.c_str(),
                         life.warReadinessPercent);
        }

        void CmdRewards(RE::TESObjectREFR*, const char*)
        {
            const auto cfg = Engine::RuntimeDriver::Get().GetConfigCopy();
            const auto st = Engine::RuntimeDriver::Get().SnapshotPersistentState();
            const auto& rw = st.followerRewards;
            const auto& ls = st.lastKnownSighting;
            ConsolePrint("=== TrueBlood Rewards, Sighting & Survival Status ===");
            ConsolePrint("  ServiceDays=%.2fd | ServiceMask=0x%X (3d/7d/14d) | PlotMask=0x%X | GiftsGiven=%u",
                         rw.playerServiceDays,
                         rw.claimedServiceMask,
                         rw.claimedPlotMask,
                         rw.giftsGivenCount);
            ConsolePrint("  WildernessCamp=%s (Fire=0x%08X, Bed=0x%08X) | MilestoneMask=0x%X",
                         cfg.enableWildernessCamping ? "ON" : "OFF",
                         st.campFireRefFormId,
                         st.campBedrollRefFormId,
                         st.milestoneAutosaveMask);
            ConsolePrint("  LastKnownMarker=%s | Known=%s | Hold=%s | Source=%s | PinRef=0x%08X",
                         cfg.enableLastKnownMapMarker ? "ON" : "OFF",
                         ls.known ? "YES" : "NO",
                         ls.hold.c_str(),
                         ls.source.c_str(),
                         ls.markerRefFormId);
            if (!rw.grantedRewardTitles.empty())
            {
                ConsolePrint("  Latest Reward: %s", rw.grantedRewardTitles.back().c_str());
            }
        }

        void CmdUninstall(RE::TESObjectREFR*, const char*)
        {
            (void)Engine::RuntimeDriver::Get().PrepareCleanUninstallNow();
            ConsolePrint("TrueBlood: Safe Uninstall teardown complete. Save your game, exit Skyrim, and run TrueBloodManager.bat.");
        }

        struct CommandEntry
        {
            const char* name;
            void (*fn)(RE::TESObjectREFR*, const char*);
        };

        constexpr CommandEntry kCommands[] = {
            {"tbdhelp", &CmdHelp},
            {"tbdstatus", &CmdStatus},
            {"tbdai", &CmdAi},
            {"tbdroster", &CmdRoster},
            {"tbddispatch", &CmdDispatch},
            {"tbdledger", &CmdLedger},
            {"tbdadvance", &CmdAdvance},
            {"tbdfallback", &CmdFallback},
            {"tbdspawn", &CmdSpawn},
            {"tbdgoto", &CmdGoto},
            {"tbdgivebooks", &CmdGiveBooks},
            {"tbdwatchtower", &CmdWatchtower},
            {"tbdwordwall", &CmdWordWall},
            {"tbdreport", &CmdReport},
            {"tbdrumors", &CmdRumors},
            {"tbdapply", &CmdApply},
            {"tbdrecruit", &CmdRecruit},
            {"tbdbleedout", &CmdBleedout},
            {"tbdrescue", &CmdRescue},
            {"tbdlineage", &CmdLineage},
            {"tbdmenu", &CmdMenu},
            {"tbdaftermath", &CmdAftermath},
            {"tbdskuldafn", &CmdSkuldafn},
            {"tbdclimax", &CmdClimax},
            {"tbdadopt", &CmdAdopt},
            {"tbdorder", &CmdOrder},
            {"tbdsculpt", &CmdSculpt},
            {"tbdsaveappearance", &CmdSaveAppearance},
            {"tbdresetappearance", &CmdResetAppearance},
            {"tbdstrategy", &CmdStrategy},
            {"tbdpoll", &CmdPoll},
            {"tbdwatch", &CmdWatch},
            {"tbdfaction", &CmdFaction},
            {"tbdrewards", &CmdRewards},
            {"tbduninstall", &CmdUninstall}
        };

        template <RE::FxDelegateHandler::CallbackFn*& TOriginal>
        void InterceptConsoleExecute(const RE::FxDelegateArgs& a_params)
        {
            if (a_params.GetArgCount() >= 1 && a_params[0].IsString())
            {
                const char* raw = a_params[0].GetString();
                if (raw)
                {
                    while (*raw && std::isspace(static_cast<unsigned char>(*raw)))
                    {
                        ++raw;
                    }
                    const char* end = raw;
                    while (*end && !std::isspace(static_cast<unsigned char>(*end)) && *end != ';')
                    {
                        ++end;
                    }
                    const auto tokenLen = static_cast<std::size_t>(end - raw);
                    if (tokenLen > 0)
                    {
                        const char* argStart = end;
                        while (*argStart && std::isspace(static_cast<unsigned char>(*argStart)))
                        {
                            ++argStart;
                        }
                        for (const auto& def : kCommands)
                        {
                            if (std::strlen(def.name) == tokenLen &&
                                _strnicmp(raw, def.name, tokenLen) == 0)
                            {
                                auto selected = RE::Console::GetSelectedRef();
                                def.fn(selected.get(), argStart);
                                return;
                            }
                        }
                    }
                }
            }

            if (TOriginal)
            {
                TOriginal(a_params);
            }
        }

        class ConsoleCallbackProxy final : public RE::FxDelegateHandler::CallbackProcessor
        {
        public:
            explicit ConsoleCallbackProxy(RE::FxDelegateHandler::CallbackProcessor* a_inner) noexcept
                : _inner(a_inner)
            {
            }

            void Process(const RE::GString& a_methodName,
                         RE::FxDelegateHandler::CallbackFn* a_method) override
            {
                if (!_inner)
                {
                    return;
                }
                const char* name = a_methodName.c_str();
                if (name && _stricmp(name, "Execute") == 0)
                {
                    g_originalExecute = a_method;
                    _inner->Process(a_methodName, &InterceptConsoleExecute<g_originalExecute>);
                    return;
                }
                if (name && _stricmp(name, "ExecuteCommand") == 0)
                {
                    g_originalExecuteCommand = a_method;
                    _inner->Process(a_methodName, &InterceptConsoleExecute<g_originalExecuteCommand>);
                    return;
                }
                _inner->Process(a_methodName, a_method);
            }

        private:
            RE::FxDelegateHandler::CallbackProcessor* _inner;
        };

        struct ConsoleAcceptHook
        {
            static void Hook(RE::Console* a_this,
                             RE::FxDelegateHandler::CallbackProcessor* a_cbReg)
            {
                ConsoleCallbackProxy proxy(a_cbReg);
                _original(a_this, &proxy);
            }

            static inline REL::Relocation<decltype(Hook)> _original;
        };
    } // namespace

    void ConsoleCommands::Install() noexcept
    {
        if (g_installed)
        {
            return;
        }
        const auto cfg = Engine::RuntimeDriver::Get().GetConfigCopy();
        if (!cfg.enableConsoleCommands)
        {
            logger::info("[TrueBlood] Console commands disabled by configuration.");
            return;
        }

        REL::Relocation<std::uintptr_t> consoleVtable{RE::VTABLE_Console[0]};
        constexpr std::size_t kAcceptSlot = 0x01;
        ConsoleAcceptHook::_original = consoleVtable.write_vfunc(kAcceptSlot, ConsoleAcceptHook::Hook);
        g_installed = true;

        logger::info("[TrueBlood] Installed {} non-destructive tbd* console commands via "
                     "Console::Accept hook.",
                     std::size(kCommands));
    }

    bool ConsoleCommands::IsInstalled() noexcept
    {
        return g_installed;
    }

    void ConsoleCommands::LogStatusToLog() noexcept
    {
        try
        {
            const auto cfg = Engine::RuntimeDriver::Get().GetConfigCopy();
            const auto st = Engine::RuntimeDriver::Get().SnapshotPersistentState();
            logger::info("[TrueBlood::Status] v{} | Pacing={} | Mortality={} | Vuln={} | Day={:.2f} | "
                         "Node={} | DB='{}' Lv.{} ({}) | Roster={}/4 | AlduinThreat={:.1f}%",
                         TRUEBLOOD_VERSION_STRING,
                         Core::ToString(cfg.pacingMode),
                         Core::ToString(cfg.mortalityMode),
                         Core::ToString(cfg.vulnerabilityMode),
                         st.clock.gameDaysPassed,
                         st.currentNodeIndex,
                         st.dragonborn.name,
                         st.dragonborn.level,
                         Core::ToString(st.dragonborn.status),
                         st.maxUnlockedSlots,
                         st.alduinThreat.threatPercent);
        }
        catch (...)
        {
        }
    }
} // namespace TrueBlood::Integrations
