#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace TrueBlood::Core
{
    enum class AftermathTargetKind : std::uint8_t
    {
        Ignore = 0,
        ClawOrPuzzleDoor = 1,
        Trap = 2,
        DungeonHostile = 3,
        WordWall = 4
    };

    struct DungeonAftermathProfile
    {
        std::string aftermathKey;
        std::string displayName;
        std::vector<std::uint32_t> cellFormIds;
        std::uint32_t locationFormId{0};
        std::vector<std::string> nameTokens;
        bool unlockClawAndPuzzleDoors{true};
        bool disarmTraps{true};
        bool cullHostiles{true};
        bool silenceWordWalls{true};
        std::uint8_t hostileCullPercent{80};
    };

    class DungeonAftermathRegistry
    {
    public:
        [[nodiscard]] static const std::vector<DungeonAftermathProfile>& Profiles();

        [[nodiscard]] static std::optional<DungeonAftermathProfile> FindProfileForCell(
            std::uint32_t a_cellFormId,
            std::uint32_t a_locationFormId,
            std::string_view a_cellEditorIdOrName,
            std::string_view a_locationName,
            const std::vector<std::string>& a_clearedAftermathKeys);

        [[nodiscard]] static bool IsAftermathKeyDungeon(std::string_view a_aftermathKey) noexcept;

        [[nodiscard]] static AftermathTargetKind ClassifyReference(
            std::string_view a_editorId,
            std::string_view a_baseName,
            bool a_isDoor,
            bool a_isActivator,
            bool a_isHostileNpc,
            bool a_isWordWall) noexcept;

        [[nodiscard]] static bool ShouldCullHostileDeterministic(
            std::uint32_t a_actorFormId,
            std::uint8_t a_cullPercent) noexcept;
    };
} // namespace TrueBlood::Core
