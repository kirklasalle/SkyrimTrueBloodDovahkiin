#include "Engine/AppearanceManager.hpp"
#include "Engine/CombatMortalityHook.hpp"
#include "Engine/HudAndWordWallHook.hpp"
#include "Engine/RuntimeDriver.hpp"
#include "Engine/SkseCoSave.hpp"
#include "Engine/VanillaWorldBridge.hpp"
#include "Integrations/ConfigPanel.hpp"
#include "Integrations/ConsoleCommands.hpp"
#include "Integrations/TrueGazeBridge.hpp"
#include "PCH.h"
#include "TrueBloodVersion.h"

#include <filesystem>

namespace
{
    spdlog::sink_ptr g_logSink;

    void InitializeLogging()
    {
        auto path = logger::log_directory();
        if (!path)
        {
            return;
        }
        const auto dir = *path;
        const auto logFile = dir / "TrueBloodDovahkiin.log";
        const auto p1 = dir / "TrueBloodDovahkiin.prev1.log";
        const auto p2 = dir / "TrueBloodDovahkiin.prev2.log";
        const auto p3 = dir / "TrueBloodDovahkiin.prev3.log";

        std::error_code ec;
        if (std::filesystem::exists(p2, ec))
        {
            std::filesystem::rename(p2, p3, ec);
        }
        if (std::filesystem::exists(p1, ec))
        {
            std::filesystem::rename(p1, p2, ec);
        }
        if (std::filesystem::exists(logFile, ec))
        {
            std::filesystem::rename(logFile, p1, ec);
        }

        g_logSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logFile.string(), true);
    }

    void ApplyLogLevel(int a_level) noexcept
    {
        spdlog::level::level_enum lvl = spdlog::level::info;
        switch (a_level)
        {
        case 0:
            lvl = spdlog::level::trace;
            break;
        case 1:
            lvl = spdlog::level::debug;
            break;
        case 2:
            lvl = spdlog::level::info;
            break;
        case 3:
            lvl = spdlog::level::warn;
            break;
        default:
            lvl = spdlog::level::err;
            break;
        }
        if (auto* log = spdlog::default_logger_raw())
        {
            log->set_level(lvl);
            log->flush_on(lvl);
        }
    }

    void MessageHandler(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg)
        {
            return;
        }

        auto& driver = TrueBlood::Engine::RuntimeDriver::Get();

        switch (a_msg->type)
        {
        case SKSE::MessagingInterface::kDataLoaded:
            driver.LoadConfigurations();
            ApplyLogLevel(driver.GetConfigCopy().logLevel);
            driver.ResetSession();
            TrueBlood::Engine::VanillaWorldBridge::Get().ResolveThinPluginForms();
            TrueBlood::Engine::AppearanceManager::Get().LoadAndApplyOnStartup();
            TrueBlood::Engine::VanillaWorldBridge::Get().RegisterEventSinks();
            TrueBlood::Engine::HudAndWordWallHook::Install();
            TrueBlood::Engine::CombatMortalityHook::Install();
            TrueBlood::Integrations::ConsoleCommands::Install();
            TrueBlood::Integrations::ConfigPanel::Get().Install();
            TrueBlood::Integrations::TrueGazeBridge::Get().Initialize();
            break;

        case SKSE::MessagingInterface::kPreLoadGame:
            driver.LoadConfigurations();
            ApplyLogLevel(driver.GetConfigCopy().logLevel);
            driver.ResetSession();
            TrueBlood::Engine::AppearanceManager::Get().ResetSession();
            TrueBlood::Integrations::ConfigPanel::Get().ResetSession();
            TrueBlood::Engine::VanillaWorldBridge::Get().ResetSessionState();
            driver.MarkCoSaveLoaded(false);
            break;

        case SKSE::MessagingInterface::kNewGame:
            driver.LoadConfigurations();
            ApplyLogLevel(driver.GetConfigCopy().logLevel);
            driver.ResetSession();
            TrueBlood::Engine::AppearanceManager::Get().ResetSession();
            TrueBlood::Integrations::ConfigPanel::Get().ResetSession();
            TrueBlood::Engine::VanillaWorldBridge::Get().ResetSessionState();
            TrueBlood::Engine::AppearanceManager::Get().LoadAndApplyOnStartup();
            TrueBlood::Engine::VanillaWorldBridge::Get().WarmDragonAbsorbAssets();
            TrueBlood::Engine::VanillaWorldBridge::Get().EnsureCustomDialogueQuestsRunning();
            driver.MarkCoSaveLoaded(false);
            TrueBlood::Integrations::ConsoleCommands::LogStatusToLog();
            break;

        case SKSE::MessagingInterface::kPostLoadGame:
            driver.LoadConfigurations();
            ApplyLogLevel(driver.GetConfigCopy().logLevel);
            TrueBlood::Engine::AppearanceManager::Get().LoadAndApplyOnStartup();
            TrueBlood::Engine::VanillaWorldBridge::Get().WarmDragonAbsorbAssets();
            TrueBlood::Engine::VanillaWorldBridge::Get().EnsureCustomDialogueQuestsRunning();
            if (driver.IsHelgenExitedOrAdoptedFast() && !driver.IsUninstallPreparedFast())
            {
                TrueBlood::Engine::VanillaWorldBridge::SuppressUncompletedMainQuests(
                    !driver.PreserveExistingPlayerShoutsFast());
            }
            if (driver.WasCoSaveLoaded())
            {
                const auto epoch = driver.SessionEpoch();
                if (auto* tasks = SKSE::GetTaskInterface())
                {
                    tasks->AddTask([epoch]() {
                        auto& drv = TrueBlood::Engine::RuntimeDriver::Get();
                        if (epoch == drv.SessionEpoch())
                        {
                            drv.SyncMapMarkerAfterLoad();
                        }
                    });
                }
            }
            if (!driver.WasCoSaveLoaded())
            {
                const auto epoch = driver.SessionEpoch();
                if (auto* tasks = SKSE::GetTaskInterface())
                {
                    tasks->AddTask([epoch]() {
                        auto& drv = TrueBlood::Engine::RuntimeDriver::Get();
                        if (epoch != drv.SessionEpoch())
                        {
                            return;
                        }
                        const auto res = drv.PreviewExistingSaveOnPostLoad();
                        if (res == TrueBlood::Engine::RuntimeDriver::AdoptionResult::NeedsMidSavePrompt)
                        {
                            TrueBlood::Integrations::ConfigPanel::Get().Open(
                                TrueBlood::Integrations::ConfigPanel::Page::MidSaveAdoptPrompt);
                        }
                        else if (res == TrueBlood::Engine::RuntimeDriver::AdoptionResult::NeedsPostAlduinPrompt)
                        {
                            TrueBlood::Integrations::ConfigPanel::Get().Open(
                                TrueBlood::Integrations::ConfigPanel::Page::PostAlduinPrompt);
                        }
                    });
                }
            }
            TrueBlood::Integrations::ConsoleCommands::LogStatusToLog();
            break;

        case SKSE::MessagingInterface::kSaveGame:
            TrueBlood::Integrations::ConsoleCommands::LogStatusToLog();
            break;

        default:
            break;
        }
    }
} // namespace

SKSEPluginInfo(.Version = SKSE::PluginDeclaration::VersionNumber{TRUEBLOOD_VERSION_MAJOR,
                                                                  TRUEBLOOD_VERSION_MINOR,
                                                                  TRUEBLOOD_VERSION_PATCH, 0},
               .Name = "TrueBloodDovahkiin",
               .Author = "Kirk LaSalle",
               .SupportEmail = "",
               .StructCompatibility = SKSE::StructCompatibility::Independent,
               .RuntimeCompatibility = SKSE::PluginDeclaration::RuntimeCompatibility(
                   SKSE::VersionIndependence::AddressLibrary),
               .MinimumSKSEVersion = SKSE::PluginDeclaration::VersionNumber{0, 0, 0, 0});

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    InitializeLogging();

    if (g_logSink)
    {
        auto log = std::make_shared<spdlog::logger>("TrueBloodDovahkiin", g_logSink);
        log->set_level(spdlog::level::info);
        log->flush_on(spdlog::level::info);
        spdlog::set_default_logger(std::move(log));
        spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
    }

    logger::info("[TrueBlood] Loading True Blood Dovahkiin v" TRUEBLOOD_VERSION_STRING
                 " by Kirk LaSalle...");

    SKSE::InitInfo initInfo{};
    initInfo.log = false;
    SKSE::Init(a_skse, initInfo);

    auto* messaging = SKSE::GetMessagingInterface();
    if (!messaging || !messaging->RegisterListener(MessageHandler))
    {
        logger::error("[TrueBlood] Failed to register SKSE messaging listener.");
        return false;
    }

    TrueBlood::Engine::SkseCoSave::Register();
    logger::info("[TrueBlood] SKSE plugin loaded successfully.");
    return true;
}
