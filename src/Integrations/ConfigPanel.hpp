#pragma once

#include "PCH.h"

#include <atomic>
#include <cstdint>

namespace TrueBlood::Integrations
{
    /// Native SE/AE/VR zero-Papyrus/zero-SkyUI Configuration Panel powered by
    /// RE::BSInputDeviceManager + RE::MessageBoxMenu.
    class ConfigPanel final : public RE::BSTEventSink<RE::InputEvent*>
    {
    public:
        enum class Page : std::uint8_t
        {
            Hub = 0,
            Simulation = 1,
            Mortality = 2,
            CompanyAndClimax = 3,
            ConfirmUninstall = 4,
            PostAlduinPrompt = 5,
            MidSaveAdoptPrompt = 6,
            JoinRolePrompt = 7,
            SidequestPollPrompt = 8,
            RoutineAndInterests = 9,
            FactionAndWar = 10,
            Simulation2 = 11,
            Simulation3 = 12,
            CompanySettings = 13,
            Hrolfrik = 14,
            Appearance = 15,
            RoutineAndInterests2 = 16
        };

        static ConfigPanel& Get();

        void Install();
        void Open(Page a_page = Page::Hub);
        void ResetSession() noexcept;
        void OnCallbackEntered(std::uintptr_t a_token) noexcept;
        [[nodiscard]] bool ConsumeForceClose() noexcept;

        [[nodiscard]] bool IsInstalled() const noexcept { return _installed; }

        RE::BSEventNotifyControl ProcessEvent(
            RE::InputEvent* const* a_event,
            RE::BSTEventSource<RE::InputEvent*>* a_source) override;

    private:
        ConfigPanel() = default;
        void ShowPageOnMainThread(Page a_page);

        bool _installed{false};
        std::atomic<std::uintptr_t> _activeCallbackToken{0u};
        std::atomic<std::int32_t> _activeCancelIndex{-1};
        std::atomic<bool> _forceCloseRequested{false};
    };
} // namespace TrueBlood::Integrations
