#pragma once

#include "PCH.h"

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
            MidSaveAdoptPrompt = 6
        };

        static ConfigPanel& Get();

        void Install();
        void Open(Page a_page = Page::Hub);

        [[nodiscard]] bool IsInstalled() const noexcept { return _installed; }

        RE::BSEventNotifyControl ProcessEvent(
            RE::InputEvent* const* a_event,
            RE::BSTEventSource<RE::InputEvent*>* a_source) override;

    private:
        ConfigPanel() = default;
        void ShowPageOnMainThread(Page a_page);

        bool _installed{false};
    };
} // namespace TrueBlood::Integrations
