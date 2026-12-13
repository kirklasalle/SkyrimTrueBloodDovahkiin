#include "Integrations/ConfigPanel.hpp"

#include "Core/Types.hpp"
#include "Engine/RuntimeDriver.hpp"
#include "Integrations/TrueGazeBridge.hpp"

#include <cstdarg>
#include <cstdio>
#include <string>

namespace TrueBlood::Integrations
{
    namespace
    {
        [[nodiscard]] std::string FormatString(const char* a_fmt, ...)
        {
            va_list args1;
            va_start(args1, a_fmt);
            va_list args2;
            va_copy(args2, args1);
            const int len = std::vsnprintf(nullptr, 0, a_fmt, args1);
            va_end(args1);
            if (len <= 0)
            {
                va_end(args2);
                return {};
            }
            std::string out(static_cast<std::size_t>(len), '\0');
            std::vsnprintf(out.data(), out.size() + 1u, a_fmt, args2);
            va_end(args2);
            return out;
        }

        class ConfigPanelCallback final : public RE::IMessageBoxCallback
        {
        public:
            explicit ConfigPanelCallback(ConfigPanel::Page a_page) noexcept
                : _page(a_page)
            {
            }

            void Run(std::uint8_t a_button) override
            {
                auto& driver = Engine::RuntimeDriver::Get();
                auto cfg = driver.GetConfigCopy();
                const auto st = driver.SnapshotPersistentState();

                switch (_page)
                {
                case ConfigPanel::Page::Hub:
                    if (a_button == 0)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation);
                    }
                    else if (a_button == 1)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Mortality);
                    }
                    else if (a_button == 2)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::CompanyAndClimax);
                    }
                    else if (a_button == 3)
                    {
                        if (driver.SaveConfigToIni())
                        {
                            RE::SendHUDMessage::ShowHUDMessage(
                                "True Blood Dovahkiin: Settings saved to TrueBloodDovahkiin.ini.");
                        }
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hub);
                    }
                    break;

                case ConfigPanel::Page::Simulation:
                    if (a_button == 0)
                    {
                        cfg.enabled = !cfg.enabled;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation);
                    }
                    else if (a_button == 1)
                    {
                        cfg.pacingMode = (cfg.pacingMode == Core::PacingMode::Elastic)
                                             ? Core::PacingMode::Strict
                                             : Core::PacingMode::Elastic;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation);
                    }
                    else if (a_button == 2)
                    {
                        if (cfg.postWatchtowerSpeedMultiplier < 1.3)
                        {
                            cfg.postWatchtowerSpeedMultiplier = 1.65;
                        }
                        else if (cfg.postWatchtowerSpeedMultiplier < 2.0)
                        {
                            cfg.postWatchtowerSpeedMultiplier = 2.25;
                        }
                        else
                        {
                            cfg.postWatchtowerSpeedMultiplier = 1.00;
                        }
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation);
                    }
                    else if (a_button == 3)
                    {
                        cfg.asymmetricLevelOffset =
                            (cfg.asymmetricLevelOffset < 6)
                                ? 8
                                : ((cfg.asymmetricLevelOffset < 10) ? 12 : 4);
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation);
                    }
                    else if (a_button == 4)
                    {
                        cfg.enableDungeonAftermath = !cfg.enableDungeonAftermath;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation);
                    }
                    else if (a_button == 5)
                    {
                        cfg.enableMidSaveAdoption = !cfg.enableMidSaveAdoption;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation);
                    }
                    else if (a_button == 6)
                    {
                        cfg.useModalRumorDialog = !cfg.useModalRumorDialog;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation);
                    }
                    else if (a_button == 7)
                    {
                        cfg.enableTrueGazeCooperation = !cfg.enableTrueGazeCooperation;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hub);
                    }
                    break;

                case ConfigPanel::Page::Mortality:
                    if (a_button == 0)
                    {
                        cfg.mortalityMode = (cfg.mortalityMode == Core::MortalityMode::Standard)
                                                ? Core::MortalityMode::Lineage
                                                : Core::MortalityMode::Standard;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Mortality);
                    }
                    else if (a_button == 1)
                    {
                        cfg.vulnerabilityMode =
                            (cfg.vulnerabilityMode == Core::VulnerabilityMode::HeroicRetreat)
                                ? Core::VulnerabilityMode::HardcoreAlduinEscalation
                                : Core::VulnerabilityMode::HeroicRetreat;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Mortality);
                    }
                    else if (a_button == 2)
                    {
                        cfg.playerBleedoutSeconds =
                            (cfg.playerBleedoutSeconds < 18.0)
                                ? 22.0
                                : ((cfg.playerBleedoutSeconds < 30.0) ? 35.0 : 15.0);
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Mortality);
                    }
                    else if (a_button == 3)
                    {
                        cfg.dragonbornRecoveryDays =
                            (cfg.dragonbornRecoveryDays < 2.5)
                                ? 3.0
                                : ((cfg.dragonbornRecoveryDays < 3.5) ? 4.0 : 2.0);
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Mortality);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hub);
                    }
                    break;

                case ConfigPanel::Page::CompanyAndClimax:
                    if (a_button == 0)
                    {
                        cfg.enableCompanyAntiBlocking = !cfg.enableCompanyAntiBlocking;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::CompanyAndClimax);
                    }
                    else if (a_button == 1)
                    {
                        (void)driver.ApplyPlayerForSlotNow(st.playerPreferredRole);
                    }
                    else if (a_button == 2)
                    {
                        if (st.earnedSkuldafnPassage)
                        {
                            (void)driver.BoardSkuldafnPassageNow();
                        }
                        else
                        {
                            RE::SendHUDMessage::ShowHUDMessage(
                                "Skuldafn Passage requires Lieutenant Standing or 85+ Worthiness before Dragonsreach.");
                        }
                    }
                    else if (a_button == 3)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::ConfirmUninstall);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hub);
                    }
                    break;

                case ConfigPanel::Page::ConfirmUninstall:
                    if (a_button == 0)
                    {
                        (void)driver.PrepareCleanUninstallNow();
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::CompanyAndClimax);
                    }
                    break;

                case ConfigPanel::Page::PostAlduinPrompt:
                    if (a_button == 0)
                    {
                        (void)driver.ConfirmPendingAdoptionNow(true);
                    }
                    else if (a_button == 1)
                    {
                        (void)driver.ConfirmPendingAdoptionNow(false);
                        RE::SendHUDMessage::ShowHUDMessage(
                            "True Blood Dovahkiin left inactive for this completed Skyrim save.");
                    }
                    break;

                case ConfigPanel::Page::MidSaveAdoptPrompt:
                    if (a_button == 0)
                    {
                        (void)driver.ConfirmPendingAdoptionNow(true);
                    }
                    else if (a_button == 1)
                    {
                        (void)driver.ConfirmPendingAdoptionNow(false);
                        RE::SendHUDMessage::ShowHUDMessage(
                            "True Blood Dovahkiin left inactive on this save (your quests were untouched).");
                    }
                    break;
                }
            }

        private:
            ConfigPanel::Page _page;
        };
    } // namespace

    ConfigPanel& ConfigPanel::Get()
    {
        static ConfigPanel instance;
        return instance;
    }

    void ConfigPanel::Install()
    {
        if (_installed)
        {
            return;
        }
        if (auto* input = RE::BSInputDeviceManager::GetSingleton())
        {
            input->AddEventSink(this);
            _installed = true;
            logger::info("[TrueBlood::UI] Registered native ConfigPanel hotkey listener (DIK={}).",
                         Engine::RuntimeDriver::Get().GetConfigCopy().configPanelHotkey);
        }
    }

    void ConfigPanel::Open(Page a_page)
    {
        if (auto* tasks = SKSE::GetTaskInterface())
        {
            tasks->AddTask([this, a_page]() { ShowPageOnMainThread(a_page); });
        }
    }

    RE::BSEventNotifyControl ConfigPanel::ProcessEvent(
        RE::InputEvent* const* a_event,
        RE::BSTEventSource<RE::InputEvent*>*)
    {
        if (!a_event)
        {
            return RE::BSEventNotifyControl::kContinue;
        }

        const auto& driver = Engine::RuntimeDriver::Get();
        const auto hotkey = driver.ConfigPanelHotkeyFast();
        const auto orderHotkey = driver.SquadOrderHotkeyFast();
        if (hotkey == 0u && orderHotkey == 0u)
        {
            return RE::BSEventNotifyControl::kContinue;
        }

        if (auto* ui = RE::UI::GetSingleton())
        {
            if (ui->IsMenuOpen(RE::MessageBoxMenu::MENU_NAME) ||
                ui->IsMenuOpen(RE::Console::MENU_NAME) ||
                ui->IsMenuOpen(RE::BookMenu::MENU_NAME))
            {
                return RE::BSEventNotifyControl::kContinue;
            }
        }

        for (auto* ev = *a_event; ev; ev = ev->next)
        {
            if (ev->eventType != RE::INPUT_EVENT_TYPE::kButton ||
                ev->device != RE::INPUT_DEVICE::kKeyboard)
            {
                continue;
            }
            const auto* btn = static_cast<const RE::ButtonEvent*>(ev);
            if (!btn->IsDown())
            {
                continue;
            }
            if (hotkey != 0u && btn->GetIDCode() == hotkey)
            {
                Open(Page::Hub);
                break;
            }
            if (orderHotkey != 0u && btn->GetIDCode() == orderHotkey)
            {
                static std::uint32_t s_cycle = 0u;
                static constexpr const char* kOrders[4] = {"follow", "hold", "flank", "rally"};
                const char* chosen = kOrders[s_cycle % 4u];
                ++s_cycle;
                const auto epoch = driver.SessionEpoch();
                if (auto* tasks = SKSE::GetTaskInterface())
                {
                    tasks->AddTask([chosen, epoch]() {
                        auto& drv = Engine::RuntimeDriver::Get();
                        if (epoch != drv.SessionEpoch())
                        {
                            return;
                        }
                        drv.IssuePlayerSquadOrder(chosen);
                    });
                }
                break;
            }
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    void ConfigPanel::ShowPageOnMainThread(Page a_page)
    {
        auto& driver = Engine::RuntimeDriver::Get();
        const auto cfg = driver.GetConfigCopy();
        const auto st = driver.SnapshotPersistentState();

        RE::BSString body;
        RE::BSTArray<RE::BSString> buttons;
        const auto tgVer = TrueGazeBridge::Get().VersionString();

        switch (a_page)
        {
        case Page::Hub:
            body = FormatString(
                       "True Blood Dovahkiin — DM Control Panel\n\n"
                       "Day %.1f | Node %u/14 (%s)\n"
                       "Dragonborn: %s Lv.%u | Climax: %s\n"
                       "Roster: %u/4 Unlocked | Alduin Threat: %.0f%%\n"
                       "Aftermath Cleared: %zu keys (%zu loaded cells)\n"
                       "SkyrimTrueGaze: %s",
                       st.clock.gameDaysPassed,
                       st.currentNodeIndex,
                       st.helgenExited ? "Live" : "Helgen",
                       st.dragonborn.name.c_str(),
                       st.dragonborn.level,
                       std::string{Core::ToString(st.climaxOutcome)}.c_str(),
                       st.maxUnlockedSlots,
                       st.alduinThreat.threatPercent,
                       st.clearedAftermathKeys.size(),
                       st.appliedAftermathCellIds.size(),
                       tgVer.c_str())
                       .c_str();
            buttons.emplace_back("Simulation & Pacing");
            buttons.emplace_back("Mortality & Vulnerability");
            buttons.emplace_back("Company & Climax");
            buttons.emplace_back("Save Config to INI");
            buttons.emplace_back("Close");
            break;

        case Page::Simulation:
            body = FormatString(
                       "Simulation & Pacing\n\n"
                       "Engine: %s | Pacing: %s\n"
                       "Post-Watchtower Speed: %.2fx\n"
                       "Asymmetric Hero Offset: +%d Lv\n"
                       "Aftermath: %s | Mid-Save Adoption: %s\n"
                       "TrueGaze Cooperation: %s (%s)",
                       cfg.enabled ? "ON" : "OFF",
                       std::string{Core::ToString(cfg.pacingMode)}.c_str(),
                       cfg.postWatchtowerSpeedMultiplier,
                       cfg.asymmetricLevelOffset,
                       cfg.enableDungeonAftermath ? "ON" : "OFF",
                       cfg.enableMidSaveAdoption ? "ON" : "OFF",
                       cfg.enableTrueGazeCooperation ? "ON" : "OFF",
                       tgVer.c_str())
                       .c_str();
            buttons.emplace_back(cfg.enabled ? "Toggle Engine: ON" : "Toggle Engine: OFF");
            buttons.emplace_back(
                cfg.pacingMode == Core::PacingMode::Elastic ? "Pacing: Elastic" : "Pacing: Strict");
            buttons.emplace_back("Cycle Speed Multiplier");
            buttons.emplace_back("Cycle Level Offset");
            buttons.emplace_back(
                cfg.enableDungeonAftermath ? "Aftermath: ON" : "Aftermath: OFF");
            buttons.emplace_back(
                cfg.enableMidSaveAdoption ? "Mid-Save Adopt: ON" : "Mid-Save Adopt: OFF");
            buttons.emplace_back(
                cfg.useModalRumorDialog ? "Modal Rumor Box: ON" : "Modal Rumor Box: OFF");
            buttons.emplace_back(
                cfg.enableTrueGazeCooperation ? "TrueGaze Interop: ON" : "TrueGaze Interop: OFF");
            buttons.emplace_back("Back");
            break;

        case Page::Mortality:
            body = FormatString(
                       "Mortality & Dragonborn Vulnerability\n\n"
                       "Player Mortality: %s\n"
                       "Dragonborn Vulnerability: %s\n"
                       "Bleedout Timer: %.0fs | Recovery: %.0fd",
                       std::string{Core::ToString(cfg.mortalityMode)}.c_str(),
                       std::string{Core::ToString(cfg.vulnerabilityMode)}.c_str(),
                       cfg.playerBleedoutSeconds,
                       cfg.dragonbornRecoveryDays)
                       .c_str();
            buttons.emplace_back(
                cfg.mortalityMode == Core::MortalityMode::Standard
                    ? "Mortality: Standard"
                    : "Mortality: Lineage");
            buttons.emplace_back(
                cfg.vulnerabilityMode == Core::VulnerabilityMode::HeroicRetreat
                    ? "DB Mode: Heroic Retreat"
                    : "DB Mode: Hardcore Alduin");
            buttons.emplace_back("Cycle Bleedout Timer");
            buttons.emplace_back("Cycle DB Recovery Days");
            buttons.emplace_back("Back");
            break;

        case Page::CompanyAndClimax:
            body = FormatString(
                       "Company & Skuldafn Climax\n\n"
                       "Standing: %s (Worthiness %.1f)\n"
                       "Anti-Blocking: %s\n"
                       "Earned Skuldafn Passage: %s",
                       std::string{Core::ToString(st.playerStanding)}.c_str(),
                       st.playerWorthinessScore,
                       cfg.enableCompanyAntiBlocking ? "ON" : "OFF",
                       st.earnedSkuldafnPassage ? "UNLOCKED" : "Locked")
                       .c_str();
            buttons.emplace_back(
                cfg.enableCompanyAntiBlocking ? "Anti-Blocking: ON" : "Anti-Blocking: OFF");
            buttons.emplace_back("Apply for Open Company Slot");
            buttons.emplace_back(st.earnedSkuldafnPassage
                                     ? "Board Odahviing (Skuldafn)"
                                     : "Skuldafn Locked (Need Lieutenant)");
            buttons.emplace_back("Prepare Clean Uninstall...");
            buttons.emplace_back("Back");
            break;

        case Page::ConfirmUninstall:
            body = "Prepare Clean Uninstall (Safe Save Teardown)\n\n"
                   "This will pause True Blood Dovahkiin, remove custom company factions/books/spells, "
                   "cleanly remove spawned Dragonborn/rival actors, re-enable any silenced Word Walls, "
                   "and restore Skyrim's vanilla Main Quest to the matching milestone.\n\n"
                   "After confirming, make a clean save, exit Skyrim, and run Clean Uninstall in TrueBloodManager.bat.";
            buttons.emplace_back("Confirm: Prepare Clean Save for Uninstall");
            buttons.emplace_back("Cancel");
            break;

        case Page::PostAlduinPrompt:
            body = "True Blood Dovahkiin — Completed Main Quest Detected\n\n"
                   "Alduin has already fallen in this save. Would you like to adopt this save into "
                   "Post-Victory Epilogue Companion Mode alongside Hrolfrik, or leave True Blood Dovahkiin inactive?";
            buttons.emplace_back("Adopt into Epilogue Mode");
            buttons.emplace_back("Leave Inactive for This Save");
            break;

        case Page::MidSaveAdoptPrompt:
        {
            const auto summary = driver.SnapshotPendingAdoptionSummary();
            body = FormatString(
                       "True Blood Dovahkiin — Existing Save Detected\n\n"
                       "Main Quest Progress Found: %u / 14 milestones completed.\n"
                       "Hrolfrik Storm-Blade can take command at %s (%s Hold) "
                       "with %u campaign quests remaining for him to lead.\n"
                       "Western Watchtower Battle: %s\n\n"
                       "Adopt this save (preserves your learned Shouts) or leave True Blood inactive?",
                       summary.plan.completedMilestonesCount,
                       summary.targetNodeName.empty() ? "Riverwood" : summary.targetNodeName.c_str(),
                       summary.targetHold.empty() ? "Whiterun" : summary.targetHold.c_str(),
                       summary.plan.remainingQuestsCount,
                       summary.plan.watchtowerAlreadyDone ? "Already Completed" : "Still Ahead (Joinable!)")
                       .c_str();
            buttons.emplace_back("Adopt This Save (Recommended)");
            buttons.emplace_back("Leave Inactive on This Save");
            break;
        }
        }

        auto cb = RE::make_smart<ConfigPanelCallback>(a_page);
        RE::MessageBoxMenu::Create(body, cb, 0u, 25, 10, buttons);
    }
} // namespace TrueBlood::Integrations
