#include "Integrations/ConfigPanel.hpp"

#include "Core/Types.hpp"
#include "Engine/AppearanceManager.hpp"
#include "Engine/RuntimeDriver.hpp"
#include "Integrations/TrueGazeBridge.hpp"

#include <RE/M/MessageBoxData.h>
#include <REX/W32/USER32.h>

#include <cstdarg>
#include <cstdio>
#include <optional>
#include <string>

namespace TrueBlood::Integrations
{
    namespace
    {
        constexpr std::uint32_t kDikEscape = 1u;
        constexpr std::uint32_t kDikTab = 15u;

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

        [[nodiscard]] bool IsKeyDownVk(std::int32_t a_vk) noexcept
        {
            const auto state = REX::W32::GetKeyState(a_vk);
            return (static_cast<std::uint16_t>(state) & 0x8000u) != 0u;
        }

        [[nodiscard]] bool IsModifierSatisfied(std::uint32_t a_mod) noexcept
        {
            constexpr std::int32_t kVkShift = 0x10;
            constexpr std::int32_t kVkControl = 0x11;
            constexpr std::int32_t kVkMenu = 0x12;
            const bool shift = IsKeyDownVk(kVkShift);
            const bool ctrl = IsKeyDownVk(kVkControl);
            const bool alt = IsKeyDownVk(kVkMenu);
            switch (a_mod)
            {
            case 1u:
                return shift && !ctrl && !alt;
            case 2u:
                return ctrl && !shift && !alt;
            case 3u:
                return alt && !shift && !ctrl;
            case 0u:
            default:
                return !shift && !ctrl && !alt;
            }
        }

        [[nodiscard]] std::string FormatHotkeyLabel(std::uint32_t a_dik, std::uint32_t a_mod)
        {
            std::string prefix;
            if (a_mod == 1u)
            {
                prefix = "Shift+";
            }
            else if (a_mod == 2u)
            {
                prefix = "Ctrl+";
            }
            else if (a_mod == 3u)
            {
                prefix = "Alt+";
            }

            switch (a_dik)
            {
            case 0u:
                return "Disabled";
            case 34u:
                return prefix + "G";
            case 66u:
                return prefix + "F8";
            case 67u:
                return prefix + "F9";
            case 68u:
                return prefix + "F10";
            default:
                return prefix + "DIK(" + std::to_string(a_dik) + ")";
            }
        }

        class ConfigPanelCallback final : public RE::IMessageBoxCallback
        {
        public:
            ConfigPanelCallback(ConfigPanel::Page a_page, std::int32_t a_cancelIdx) noexcept
                : _page(a_page)
                , _cancelIdx(a_cancelIdx)
            {
            }

            void Run(std::uint8_t a_button) override
            {
                ConfigPanel::Get().OnCallbackEntered(reinterpret_cast<std::uintptr_t>(this));
                const bool forceClose = ConfigPanel::Get().ConsumeForceClose();
                if (forceClose && static_cast<std::int32_t>(a_button) == _cancelIdx)
                {
                    return;
                }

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
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hrolfrik);
                    }
                    else if (a_button == 4)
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
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation2);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hub);
                    }
                    break;

                case ConfigPanel::Page::Simulation2:
                    if (a_button == 0)
                    {
                        cfg.enableDungeonAftermath = !cfg.enableDungeonAftermath;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation2);
                    }
                    else if (a_button == 1)
                    {
                        cfg.enableMidSaveAdoption = !cfg.enableMidSaveAdoption;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation2);
                    }
                    else if (a_button == 2)
                    {
                        cfg.useModalRumorDialog = !cfg.useModalRumorDialog;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation2);
                    }
                    else if (a_button == 3)
                    {
                        cfg.enableTrueGazeCooperation = !cfg.enableTrueGazeCooperation;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation2);
                    }
                    else if (a_button == 4)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation3);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation);
                    }
                    break;

                case ConfigPanel::Page::Simulation3:
                    if (a_button == 0)
                    {
                        cfg.enableMilestoneAutosaves = !cfg.enableMilestoneAutosaves;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation3);
                    }
                    else if (a_button == 1)
                    {
                        cfg.enableLastKnownMapMarker = !cfg.enableLastKnownMapMarker;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation3);
                    }
                    else if (a_button == 2)
                    {
                        if (cfg.configPanelHotkey == 66u && cfg.configPanelModifier == 2u)
                        {
                            cfg.configPanelHotkey = 66u;
                            cfg.configPanelModifier = 1u; // Shift+F8
                        }
                        else if (cfg.configPanelHotkey == 66u && cfg.configPanelModifier == 1u)
                        {
                            cfg.configPanelHotkey = 67u;
                            cfg.configPanelModifier = 0u; // F9
                        }
                        else if (cfg.configPanelHotkey == 67u && cfg.configPanelModifier == 0u)
                        {
                            cfg.configPanelHotkey = 68u;
                            cfg.configPanelModifier = 1u; // Shift+F10
                        }
                        else
                        {
                            cfg.configPanelHotkey = 66u;
                            cfg.configPanelModifier = 2u; // Ctrl+F8
                        }
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation3);
                    }
                    else if (a_button == 3)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Simulation2);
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
                        (void)driver.ApplyPlayerForSlotNow(st.playerPreferredRole);
                    }
                    else if (a_button == 1)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::SidequestPollPrompt);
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
                        ConfigPanel::Get().Open(ConfigPanel::Page::CompanySettings);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hub);
                    }
                    break;

                case ConfigPanel::Page::CompanySettings:
                    if (a_button == 0)
                    {
                        cfg.enableCompanyAntiBlocking = !cfg.enableCompanyAntiBlocking;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::CompanySettings);
                    }
                    else if (a_button == 1)
                    {
                        cfg.enableFollowerRewards = !cfg.enableFollowerRewards;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::CompanySettings);
                    }
                    else if (a_button == 2)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::ConfirmUninstall);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::CompanyAndClimax);
                    }
                    break;

                case ConfigPanel::Page::Hrolfrik:
                    if (a_button == 0)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Appearance);
                    }
                    else if (a_button == 1)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::RoutineAndInterests);
                    }
                    else if (a_button == 2)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::FactionAndWar);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hub);
                    }
                    break;

                case ConfigPanel::Page::Appearance:
                    if (a_button == 0)
                    {
                        (void)Engine::AppearanceManager::Get().BeginSculptSession();
                    }
                    else if (a_button == 1)
                    {
                        (void)Engine::AppearanceManager::Get().SaveCurrentPlayerAsDragonborn();
                        ConfigPanel::Get().Open(ConfigPanel::Page::Appearance);
                    }
                    else if (a_button == 2)
                    {
                        (void)Engine::AppearanceManager::Get().ResetSavedAppearance();
                        ConfigPanel::Get().Open(ConfigPanel::Page::Appearance);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hrolfrik);
                    }
                    break;

                case ConfigPanel::Page::ConfirmUninstall:
                    if (a_button == 0)
                    {
                        (void)driver.PrepareCleanUninstallNow();
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::CompanySettings);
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

                case ConfigPanel::Page::JoinRolePrompt:
                    if (a_button == 0)
                    {
                        (void)driver.ApplyPlayerForSlotNow(Core::FollowerRole::Vanguard);
                    }
                    else if (a_button == 1)
                    {
                        (void)driver.ApplyPlayerForSlotNow(Core::FollowerRole::Ranged);
                    }
                    else if (a_button == 2)
                    {
                        (void)driver.ApplyPlayerForSlotNow(Core::FollowerRole::Healer);
                    }
                    else if (a_button == 3)
                    {
                        (void)driver.ApplyPlayerForSlotNow(Core::FollowerRole::Scout);
                    }
                    break;

                case ConfigPanel::Page::SidequestPollPrompt:
                    if (a_button <= 2u)
                    {
                        std::optional<bool> vote = std::nullopt;
                        if (a_button == 0u)
                        {
                            vote = true;
                        }
                        else if (a_button == 1u)
                        {
                            vote = false;
                        }
                        const auto questTitle = driver.LastDetectedSidequest();
                        const auto poll = driver.PollCompanySidequestNow(questTitle, vote);
                        const std::string hudMsg = FormatString(
                            "Poll '%s': %s (Yes=%u No=%u)",
                            poll.questTitle.c_str(),
                            poll.approved ? "APPROVED" : "DEFERRED",
                            poll.yesVotes,
                            poll.noVotes);
                        RE::SendHUDMessage::ShowHUDMessage(hudMsg.c_str());
                        logger::info("[TrueBlood::Poll] Sidequest '{}' -> {} (Y={} N={})",
                                     poll.questTitle,
                                     poll.approved ? "APPROVED" : "DEFERRED",
                                     poll.yesVotes,
                                     poll.noVotes);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::CompanyAndClimax);
                    }
                    break;

                case ConfigPanel::Page::RoutineAndInterests:
                    if (a_button == 0)
                    {
                        driver.SetDragonbornRoutineOverrideNow("auto");
                        ConfigPanel::Get().Open(ConfigPanel::Page::RoutineAndInterests);
                    }
                    else if (a_button == 1)
                    {
                        driver.SetDragonbornRoutineOverrideNow("alchemy");
                        ConfigPanel::Get().Open(ConfigPanel::Page::RoutineAndInterests);
                    }
                    else if (a_button == 2)
                    {
                        driver.SetDragonbornRoutineOverrideNow("cook");
                        ConfigPanel::Get().Open(ConfigPanel::Page::RoutineAndInterests);
                    }
                    else if (a_button == 3)
                    {
                        driver.SetDragonbornRoutineOverrideNow("fish");
                        ConfigPanel::Get().Open(ConfigPanel::Page::RoutineAndInterests);
                    }
                    else if (a_button == 4)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::RoutineAndInterests2);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hrolfrik);
                    }
                    break;

                case ConfigPanel::Page::RoutineAndInterests2:
                    if (a_button == 0)
                    {
                        driver.SetDragonbornRoutineOverrideNow("hunt");
                        ConfigPanel::Get().Open(ConfigPanel::Page::RoutineAndInterests2);
                    }
                    else if (a_button == 1)
                    {
                        driver.SetDragonbornRoutineOverrideNow("quest");
                        ConfigPanel::Get().Open(ConfigPanel::Page::RoutineAndInterests2);
                    }
                    else if (a_button == 2)
                    {
                        cfg.flyOnTheWallNarration = !cfg.flyOnTheWallNarration;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::RoutineAndInterests2);
                    }
                    else if (a_button == 3)
                    {
                        cfg.enableWildernessCamping = !cfg.enableWildernessCamping;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::RoutineAndInterests2);
                    }
                    else if (a_button == 4)
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::RoutineAndInterests);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hrolfrik);
                    }
                    break;

                case ConfigPanel::Page::FactionAndWar:
                {
                    const auto life = driver.SnapshotLifeState();
                    if (a_button == 0)
                    {
                        const auto nextIdx = (static_cast<std::uint8_t>(life.guildAllegiance) + 1u) % 5u;
                        const auto nextGuild = static_cast<Core::GuildAllegiance>(nextIdx);
                        driver.SetDragonbornGuildNow(nextGuild);
                        cfg.dragonbornGuildPreference =
                            (nextGuild == Core::GuildAllegiance::Undecided)
                                ? "Auto"
                                : std::string{Core::ToString(nextGuild)};
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::FactionAndWar);
                    }
                    else if (a_button == 1)
                    {
                        const auto nextIdx = (static_cast<std::uint8_t>(life.civilWarStance) + 1u) % 3u;
                        const auto nextStance = static_cast<Core::CivilWarStance>(nextIdx);
                        driver.SetDragonbornWarStanceNow(nextStance);
                        cfg.dragonbornWarStance =
                            (nextStance == Core::CivilWarStance::NeutralMediator)
                                ? "Neutral"
                                : (nextStance == Core::CivilWarStance::ImperialLegion
                                       ? "Imperial"
                                       : "Stormcloak");
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::FactionAndWar);
                    }
                    else if (a_button == 2)
                    {
                        const auto suggested = driver.SuggestNextPremierSidequestNow();
                        driver.RecordDetectedSidequest(suggested);
                        ConfigPanel::Get().Open(ConfigPanel::Page::SidequestPollPrompt);
                    }
                    else if (a_button == 3)
                    {
                        cfg.enablePremierSidequests = !cfg.enablePremierSidequests;
                        driver.UpdateConfigLive(cfg);
                        ConfigPanel::Get().Open(ConfigPanel::Page::FactionAndWar);
                    }
                    else
                    {
                        ConfigPanel::Get().Open(ConfigPanel::Page::Hrolfrik);
                    }
                    break;
                }
                }
            }

        private:
            ConfigPanel::Page _page;
            std::int32_t _cancelIdx{-1};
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
            const auto cfg = Engine::RuntimeDriver::Get().GetConfigCopy();
            logger::info("[TrueBlood::UI] Registered native ConfigPanel hotkey listener ({}, DIK={}, mod={}).",
                         FormatHotkeyLabel(cfg.configPanelHotkey, cfg.configPanelModifier),
                         cfg.configPanelHotkey,
                         cfg.configPanelModifier);
        }
    }

    void ConfigPanel::Open(Page a_page)
    {
        if (auto* tasks = SKSE::GetTaskInterface())
        {
            tasks->AddTask([this, a_page]() { ShowPageOnMainThread(a_page); });
        }
    }

    void ConfigPanel::ResetSession() noexcept
    {
        _activeCallbackToken.store(0u, std::memory_order_release);
        _activeCancelIndex.store(-1, std::memory_order_release);
        _forceCloseRequested.store(false, std::memory_order_release);
    }

    void ConfigPanel::OnCallbackEntered(std::uintptr_t a_token) noexcept
    {
        std::uintptr_t expected = a_token;
        if (_activeCallbackToken.compare_exchange_strong(expected, 0u, std::memory_order_acq_rel))
        {
            _activeCancelIndex.store(-1, std::memory_order_release);
        }
    }

    bool ConfigPanel::ConsumeForceClose() noexcept
    {
        return _forceCloseRequested.exchange(false, std::memory_order_acq_rel);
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
        const auto hotkeyMod = driver.ConfigPanelModifierFast();
        const auto orderHotkey = driver.SquadOrderHotkeyFast();
        const auto orderMod = driver.SquadOrderModifierFast();

        bool messageBoxOpen = false;
        if (auto* ui = RE::UI::GetSingleton())
        {
            if (ui->IsMenuOpen(RE::Console::MENU_NAME) ||
                ui->IsMenuOpen(RE::BookMenu::MENU_NAME))
            {
                return RE::BSEventNotifyControl::kContinue;
            }
            messageBoxOpen = ui->IsMenuOpen(RE::MessageBoxMenu::MENU_NAME);
        }

        if (messageBoxOpen)
        {
            if (REL::Module::IsVR())
            {
                return RE::BSEventNotifyControl::kContinue;
            }
            const auto activeToken = _activeCallbackToken.load(std::memory_order_acquire);
            const auto cancelIdx = _activeCancelIndex.load(std::memory_order_acquire);
            if (activeToken == 0u || cancelIdx < 0)
            {
                return RE::BSEventNotifyControl::kContinue;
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
                const auto code = btn->GetIDCode();
                const bool isPanelHotkey =
                    (hotkey != 0u && code == hotkey && IsModifierSatisfied(hotkeyMod));
                const bool isEsc = (code == kDikEscape);
                const bool isTab = (code == kDikTab);
                if (!isEsc && !isTab && !isPanelHotkey)
                {
                    continue;
                }

                const bool forceClose = (isEsc || isPanelHotkey);
                if (forceClose)
                {
                    _forceCloseRequested.store(true, std::memory_order_release);
                }
                const auto epoch = driver.SessionEpoch();
                if (auto* tasks = SKSE::GetTaskInterface())
                {
                    tasks->AddTask([this, activeToken, cancelIdx, epoch]() {
                        if (epoch != Engine::RuntimeDriver::Get().SessionEpoch() ||
                            _activeCallbackToken.load(std::memory_order_acquire) != activeToken)
                        {
                            return;
                        }
                        bool shouldSelect = false;
                        {
                            RE::BSSpinLockGuard lock(RE::MessageBoxMenu::GetQueueLock());
                            if (auto* data = RE::MessageBoxMenu::GetCurrentMessageBoxData())
                            {
                                shouldSelect =
                                    (reinterpret_cast<std::uintptr_t>(data->callback.get()) ==
                                     activeToken);
                            }
                        }
                        if (shouldSelect)
                        {
                            RE::MessageBoxMenu::SelectOption(cancelIdx);
                        }
                    });
                }
                break;
            }
            return RE::BSEventNotifyControl::kContinue;
        }

        if (hotkey == 0u && orderHotkey == 0u)
        {
            return RE::BSEventNotifyControl::kContinue;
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
            if (hotkey != 0u && btn->GetIDCode() == hotkey && IsModifierSatisfied(hotkeyMod))
            {
                Open(Page::Hub);
                break;
            }
            if (orderHotkey != 0u && btn->GetIDCode() == orderHotkey &&
                IsModifierSatisfied(orderMod))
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
        const auto life = driver.SnapshotLifeState();

        RE::BSString body;
        RE::BSTArray<RE::BSString> buttons;
        const auto tgVer = TrueGazeBridge::Get().VersionString();

        const auto panelHotkeyStr =
            FormatHotkeyLabel(cfg.configPanelHotkey, cfg.configPanelModifier);
        const auto goalStr = std::string{Core::ToString(st.economy.activeGoal)};
        const bool hasAppearance = Engine::AppearanceManager::Get().HasSavedAppearance();

        switch (a_page)
        {
        case Page::Hub:
            body = FormatString(
                       "True Blood Dovahkiin — DM Panel [%s | Esc: Close | Tab: Back]\n\n"
                       "Day %.1f | Node %u/14 (%s)\n"
                       "Dragonborn: %s Lv.%u | Climax: %s\n"
                       "Appearance: %s | Activity: %s\n"
                       "Strategy: %s | Gold: %u | Potions: %u\n"
                       "Roster: %u/4 Unlocked | Alduin Threat: %.0f%%\n"
                       "Aftermath: %zu keys (%zu cells) | TrueGaze: %s",
                       panelHotkeyStr.c_str(),
                       st.clock.gameDaysPassed,
                       st.currentNodeIndex,
                       st.helgenExited ? "Live" : "Helgen",
                       st.dragonborn.name.c_str(),
                       st.dragonborn.level,
                       std::string{Core::ToString(st.climaxOutcome)}.c_str(),
                       hasAppearance ? "Custom Saved" : "Default Nord",
                       std::string{Core::ToString(life.currentActivity)}.c_str(),
                       goalStr.c_str(),
                       st.economy.goldSeptims,
                       st.economy.potionsPurchased,
                       st.maxUnlockedSlots,
                       st.alduinThreat.threatPercent,
                       st.clearedAftermathKeys.size(),
                       st.appliedAftermathCellIds.size(),
                       tgVer.c_str())
                       .c_str();
            buttons.emplace_back("Simulation");
            buttons.emplace_back("Mortality");
            buttons.emplace_back("Company");
            buttons.emplace_back("Hrolfrik");
            buttons.emplace_back("Save INI");
            buttons.emplace_back("Close");
            break;

        case Page::Simulation:
            body = FormatString(
                       "Simulation & Pacing (1/3) [Esc: Close | Tab: Back]\n\n"
                       "1. Master Engine: %s\n"
                       "2. Pacing Mode: %s\n"
                       "3. Post-Watchtower Speed: %.2fx\n"
                       "4. Asymmetric Hero Offset: +%d Lv",
                       cfg.enabled ? "ON" : "OFF",
                       std::string{Core::ToString(cfg.pacingMode)}.c_str(),
                       cfg.postWatchtowerSpeedMultiplier,
                       cfg.asymmetricLevelOffset)
                       .c_str();
            buttons.emplace_back(cfg.enabled ? "Engine: ON" : "Engine: OFF");
            buttons.emplace_back("Pacing");
            buttons.emplace_back("Speed");
            buttons.emplace_back("Lv Offset");
            buttons.emplace_back("Next (2/3)");
            buttons.emplace_back("Back");
            break;

        case Page::Simulation2:
            body = FormatString(
                       "Simulation — World & UI (2/3) [Esc: Close | Tab: Back]\n\n"
                       "1. Persistent Dungeon Aftermath: %s\n"
                       "2. Mid-Save Adoption: %s\n"
                       "3. Modal Rumor Dialog: %s (Default OFF = 2-Beat HUD)\n"
                       "4. SkyrimTrueGaze Interop: %s (%s)",
                       cfg.enableDungeonAftermath ? "ON" : "OFF",
                       cfg.enableMidSaveAdoption ? "ON" : "OFF",
                       cfg.useModalRumorDialog ? "ON" : "OFF",
                       cfg.enableTrueGazeCooperation ? "ON" : "OFF",
                       tgVer.c_str())
                       .c_str();
            buttons.emplace_back("Aftermath");
            buttons.emplace_back("Mid-Save");
            buttons.emplace_back("Rumor Box");
            buttons.emplace_back("TrueGaze");
            buttons.emplace_back("Next (3/3)");
            buttons.emplace_back("Back");
            break;

        case Page::Simulation3:
            body = FormatString(
                       "Simulation — Saves, Map & Hotkey (3/3) [Esc: Close]\n\n"
                       "1. Milestone Autosaves: %s\n"
                       "2. Last-Known Map Pin: %s\n"
                       "3. Panel Hotkey: %s",
                       cfg.enableMilestoneAutosaves ? "ON" : "OFF",
                       cfg.enableLastKnownMapMarker ? "ON" : "OFF",
                       panelHotkeyStr.c_str())
                       .c_str();
            buttons.emplace_back("Autosaves");
            buttons.emplace_back("Map Pin");
            buttons.emplace_back("Hotkey");
            buttons.emplace_back("Prev (2/3)");
            buttons.emplace_back("Hub");
            break;

        case Page::Mortality:
            body = FormatString(
                       "Mortality & Dragonborn Vulnerability [Esc: Close | Tab: Back]\n\n"
                       "1. Player Mortality: %s\n"
                       "2. Dragonborn Mode: %s\n"
                       "3. Bleedout Timer: %.0fs\n"
                       "4. DB Recovery Days: %.0fd",
                       std::string{Core::ToString(cfg.mortalityMode)}.c_str(),
                       std::string{Core::ToString(cfg.vulnerabilityMode)}.c_str(),
                       cfg.playerBleedoutSeconds,
                       cfg.dragonbornRecoveryDays)
                       .c_str();
            buttons.emplace_back("Mortality");
            buttons.emplace_back("DB Mode");
            buttons.emplace_back("Bleedout");
            buttons.emplace_back("Recovery");
            buttons.emplace_back("Back");
            break;

        case Page::CompanyAndClimax:
            body = FormatString(
                       "Company & Skuldafn Climax [Esc: Close | Tab: Back]\n\n"
                       "Standing: %s (Worthiness %.1f)\n"
                       "Service Days: %.1fd | Rewards Earned: %u\n"
                       "Last Sighting: %s (%s)\n"
                       "Anti-Blocking: %s | Follower Rewards: %s\n"
                       "Skuldafn Passage: %s",
                       std::string{Core::ToString(st.playerStanding)}.c_str(),
                       st.playerWorthinessScore,
                       st.followerRewards.playerServiceDays,
                       st.followerRewards.giftsGivenCount,
                       st.lastKnownSighting.known ? st.lastKnownSighting.hold.c_str() : "None",
                       st.lastKnownSighting.source.c_str(),
                       cfg.enableCompanyAntiBlocking ? "ON" : "OFF",
                       cfg.enableFollowerRewards ? "ON" : "OFF",
                       st.earnedSkuldafnPassage ? "UNLOCKED" : "Locked (Need Lieutenant)")
                       .c_str();
            buttons.emplace_back("Apply Slot");
            buttons.emplace_back("Poll Quest");
            buttons.emplace_back("Skuldafn");
            buttons.emplace_back("Settings");
            buttons.emplace_back("Back");
            break;

        case Page::CompanySettings:
            body = FormatString(
                       "Company Settings & Uninstall [Esc: Close | Tab: Back]\n\n"
                       "1. Anti-Blocking (Doorway Nudge): %s\n"
                       "2. Follower Service & Artifact Rewards: %s\n"
                       "3. Clean Uninstall: Safely restores vanilla MQ",
                       cfg.enableCompanyAntiBlocking ? "ON" : "OFF",
                       cfg.enableFollowerRewards ? "ON" : "OFF")
                       .c_str();
            buttons.emplace_back("Anti-Block");
            buttons.emplace_back("Rewards");
            buttons.emplace_back("Uninstall...");
            buttons.emplace_back("Back");
            break;

        case Page::Hrolfrik:
            body = FormatString(
                       "Hrolfrik Storm-Blade Studio [Esc: Close | Tab: Back]\n\n"
                       "Level: %u | Gold: %u | Strategy: %s\n"
                       "Saved Appearance: %s\n"
                       "Current Activity: %s (Hour %.1f)\n"
                       "Guild: %s | War Stance: %s",
                       st.dragonborn.level,
                       st.economy.goldSeptims,
                       goalStr.c_str(),
                       hasAppearance ? "Custom Saved" : "Default Nord",
                       std::string{Core::ToString(life.currentActivity)}.c_str(),
                       life.lastGameHour,
                       std::string{Core::ToString(life.guildAllegiance)}.c_str(),
                       std::string{Core::ToString(life.civilWarStance)}.c_str())
                       .c_str();
            buttons.emplace_back("Appearance");
            buttons.emplace_back("Habits");
            buttons.emplace_back("Factions");
            buttons.emplace_back("Back");
            break;

        case Page::Appearance:
            body = FormatString(
                       "Hrolfrik Appearance Studio [Esc: Close | Tab: Back]\n\n"
                       "Saved Preset: %s\n"
                       "File: Data/SKSE/Plugins/TrueBloodDovahkiin/DragonbornAppearance.json\n\n"
                       "• Sculpt (RaceMenu): Opens RaceMenu to build Hrolfrik, then restores you.\n"
                       "• Copy My Look: Saves your current look permanently to Hrolfrik.\n"
                       "• Reset Default: Removes custom preset (restores default on restart).",
                       hasAppearance ? "Custom Preset Active" : "Default Nord (Unmodified)")
                       .c_str();
            buttons.emplace_back("Sculpt (RaceMenu)");
            buttons.emplace_back("Copy My Look");
            buttons.emplace_back("Reset Default");
            buttons.emplace_back("Back");
            break;

        case Page::ConfirmUninstall:
            body = "Prepare Clean Uninstall (Safe Save Teardown)\n\n"
                   "This will pause True Blood Dovahkiin, remove custom company factions/books/spells, "
                   "cleanly remove spawned Dragonborn/rival actors, re-enable any silenced Word Walls, "
                   "and restore Skyrim's vanilla Main Quest to the matching milestone.\n\n"
                   "After confirming, make a clean save, exit Skyrim, and run Clean Uninstall in TrueBloodManager.bat.";
            buttons.emplace_back("Confirm Uninstall");
            buttons.emplace_back("Cancel");
            break;

        case Page::PostAlduinPrompt:
            body = "True Blood Dovahkiin — Completed Main Quest Detected\n\n"
                   "Alduin has already fallen in this save. Would you like to adopt this save into "
                   "Post-Victory Epilogue Companion Mode alongside Hrolfrik, or leave True Blood Dovahkiin inactive?";
            buttons.emplace_back("Adopt Epilogue");
            buttons.emplace_back("Leave Inactive");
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
            buttons.emplace_back("Adopt Save");
            buttons.emplace_back("Leave Inactive");
            break;
        }

        case Page::JoinRolePrompt:
            body = FormatString(
                       "Apply to Hrolfrik's Shield-Company [Esc: Close]\n\n"
                       "Current Standing: %s (Worthiness %.1f) | Slots: %u / 4\n\n"
                       "Roles: Vanguard (Shield & Blade) | Ranged (Bow / Spells)\n"
                       "Healer (Restoration) | Scout (Recon & Flank)",
                       std::string{Core::ToString(st.playerStanding)}.c_str(),
                       st.playerWorthinessScore,
                       st.maxUnlockedSlots)
                       .c_str();
            buttons.emplace_back("Vanguard");
            buttons.emplace_back("Ranged");
            buttons.emplace_back("Healer");
            buttons.emplace_back("Scout");
            buttons.emplace_back("Cancel");
            break;

        case Page::SidequestPollPrompt:
        {
            const auto questTitle = driver.LastDetectedSidequest();
            body = FormatString(
                       "Shield-Company Sidequest Council [Esc: Close | Tab: Back]\n\n"
                       "Proposed Detour: %s\n"
                       "Hrolfrik Strategy: %s | Gold: %u | Alduin Threat: %.0f%%\n\n"
                       "Cast your vote before the Shield-Company weighs in:",
                       questTitle.c_str(),
                       goalStr.c_str(),
                       st.economy.goldSeptims,
                       st.alduinThreat.threatPercent)
                       .c_str();
            buttons.emplace_back("Vote YES");
            buttons.emplace_back("Vote NO");
            buttons.emplace_back("Abstain");
            buttons.emplace_back("Back");
            break;
        }

        case Page::RoutineAndInterests:
            body = FormatString(
                       "Hrolfrik's Daily Habits (1/2) [Esc: Close | Tab: Back]\n\n"
                       "Current Activity: %s (Hour %.1f) | Mode: %s\n"
                       "Meals Cooked/Eaten: %u / %u | Fish: %u | Game Hunted: %u\n"
                       "Potions Brewed: %u | Poisons Brewed: %u",
                       std::string{Core::ToString(life.currentActivity)}.c_str(),
                       life.lastGameHour,
                       life.preferredRoutineOverride.empty()
                           ? "Auto Circadian"
                           : life.preferredRoutineOverride.c_str(),
                       life.mealsCooked,
                       life.mealsEaten,
                       life.fishCaught,
                       life.gameHunted,
                       life.potionsBrewed,
                       life.poisonsBrewed)
                       .c_str();
            buttons.emplace_back("Auto");
            buttons.emplace_back("Alchemy");
            buttons.emplace_back("Cook");
            buttons.emplace_back("Fish");
            buttons.emplace_back("More (2/2)");
            buttons.emplace_back("Back");
            break;

        case Page::RoutineAndInterests2:
            body = FormatString(
                       "Hrolfrik's Daily Habits & Toggles (2/2) [Esc: Close]\n\n"
                       "Current Activity: %s | Mode: %s\n"
                       "1. Fly-on-the-Wall Cues: %s\n"
                       "2. Wilderness Camping & Torch Warmth: %s",
                       std::string{Core::ToString(life.currentActivity)}.c_str(),
                       life.preferredRoutineOverride.empty()
                           ? "Auto Circadian"
                           : life.preferredRoutineOverride.c_str(),
                       cfg.flyOnTheWallNarration ? "ON" : "OFF",
                       cfg.enableWildernessCamping ? "ON" : "OFF")
                       .c_str();
            buttons.emplace_back("Hunt");
            buttons.emplace_back("Quest");
            buttons.emplace_back("Cues");
            buttons.emplace_back("Camp");
            buttons.emplace_back("Prev (1/2)");
            buttons.emplace_back("Back");
            break;

        case Page::FactionAndWar:
        {
            const auto nextSidequest = driver.SuggestNextPremierSidequestNow();
            body = FormatString(
                       "Factions, War & Council [Esc: Close | Tab: Back]\n\n"
                       "1. Guild Allegiance: %s\n"
                       "2. War / Council Stance: %s\n"
                       "3. Premier Sidequests: %s (Completed: %zu)\n"
                       "War Readiness: %.0f%% | Council Prepared: %s\n"
                       "Next Suggested Quest: %s",
                       std::string{Core::ToString(life.guildAllegiance)}.c_str(),
                       std::string{Core::ToString(life.civilWarStance)}.c_str(),
                       cfg.enablePremierSidequests ? "ON" : "OFF",
                       life.completedPremierSidequests.size(),
                       life.warReadinessPercent,
                       life.councilPrepComplete ? "YES" : "In Progress",
                       nextSidequest.c_str())
                       .c_str();
            buttons.emplace_back("Guild");
            buttons.emplace_back("War Stance");
            buttons.emplace_back("Poll Quest");
            buttons.emplace_back("Sidequests");
            buttons.emplace_back("Back");
            break;
        }
        }

        const auto cancelIdx = static_cast<std::int32_t>(buttons.size()) - 1;
        auto cb = RE::make_smart<ConfigPanelCallback>(a_page, cancelIdx);
        _forceCloseRequested.store(false, std::memory_order_release);
        _activeCancelIndex.store(cancelIdx, std::memory_order_release);
        _activeCallbackToken.store(reinterpret_cast<std::uintptr_t>(cb.get()),
                                   std::memory_order_release);

        if (!RE::MessageBoxMenu::Create(body, cb, 0u, 25, 10, buttons))
        {
            _activeCallbackToken.store(0u, std::memory_order_release);
            _activeCancelIndex.store(-1, std::memory_order_release);
            return;
        }

        if (!REL::Module::IsVR())
        {
            RE::BSSpinLockGuard lock(RE::MessageBoxMenu::GetQueueLock());
            if (auto* data = RE::MessageBoxMenu::GetCurrentMessageBoxData();
                data && data->callback.get() == cb.get())
            {
                data->cancelButtonIndex = cancelIdx;
                data->isCancellable = true;
                data->verticalButtons = (buttons.size() > 2u);
            }
        }
    }
} // namespace TrueBlood::Integrations
