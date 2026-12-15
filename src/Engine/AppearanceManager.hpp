#pragma once

#include <cstdint>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace RE
{
    class Actor;
    class TESNPC;
}

namespace TrueBlood::Engine
{
    struct SavedFormRef
    {
        std::string plugin;
        std::uint32_t localId{0};
    };

    struct SavedTintLayer
    {
        std::uint32_t rgba{0};
        std::uint16_t index{0};
        std::uint16_t preset{0};
        std::uint16_t interpolation{0};
    };

    struct DragonbornAppearancePreset
    {
        bool valid{false};
        bool female{false};
        float weight{50.0f};
        float height{1.0f};
        std::uint32_t bodyTintRgba{0};
        std::string fullName;
        SavedFormRef race{};
        SavedFormRef hairColor{};
        SavedFormRef faceDetails{};
        std::vector<SavedFormRef> headParts;
        std::vector<float> faceMorphs;
        std::vector<std::int32_t> faceParts;
        std::vector<SavedTintLayer> tintLayers;
    };

    class AppearanceManager
    {
    public:
        static AppearanceManager& Get();

        void LoadAndApplyOnStartup();
        void ResetSession();

        /// Opens native RaceSexMenu on the player, lets the user sculpt, then saves & restores player.
        bool BeginSculptSession();
        void OnRaceSexMenuClosed();

        /// Saves the player's current appearance permanently as Hrolfrik's appearance.
        bool SaveCurrentPlayerAsDragonborn();

        /// Deletes the custom appearance file and restores HUD notification.
        bool ResetSavedAppearance();

        [[nodiscard]] bool HasSavedAppearance() const noexcept;
        [[nodiscard]] static std::filesystem::path AppearanceJsonPath();

    private:
        AppearanceManager() = default;

        bool CaptureFromNpc(const RE::TESNPC* a_npc, DragonbornAppearancePreset& a_out) const;
        bool ApplyPresetToNpc(const DragonbornAppearancePreset& a_preset,
                              RE::TESNPC* a_targetBase,
                              RE::Actor* a_liveActor) const;
        bool SavePresetToFile(const DragonbornAppearancePreset& a_preset) const;
        bool LoadPresetFromFile(DragonbornAppearancePreset& a_out) const;

        mutable std::mutex _mutex;
        bool _sculptSessionActive{false};
        std::optional<DragonbornAppearancePreset> _playerBackup;
    };
} // namespace TrueBlood::Engine
