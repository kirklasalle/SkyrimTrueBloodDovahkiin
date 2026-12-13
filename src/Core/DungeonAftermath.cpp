#include "Core/DungeonAftermath.hpp"

#include <algorithm>
#include <array>
#include <cctype>

namespace TrueBlood::Core
{
    namespace
    {
        [[nodiscard]] std::string ToLowerCopy(std::string_view a_sv)
        {
            std::string out{a_sv};
            std::transform(out.begin(), out.end(), out.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }

        [[nodiscard]] bool ContainsCaseInsensitive(std::string_view a_haystack,
                                                   std::string_view a_needle) noexcept
        {
            if (a_needle.empty() || a_haystack.size() < a_needle.size())
            {
                return false;
            }
            const auto it = std::search(
                a_haystack.begin(), a_haystack.end(),
                a_needle.begin(), a_needle.end(),
                [](char a, char b) {
                    return std::tolower(static_cast<unsigned char>(a)) ==
                           std::tolower(static_cast<unsigned char>(b));
                });
            return it != a_haystack.end();
        }

        [[nodiscard]] bool ContainsAnyToken(std::string_view a_text,
                                            std::initializer_list<std::string_view> a_tokens) noexcept
        {
            for (const auto tok : a_tokens)
            {
                if (ContainsCaseInsensitive(a_text, tok))
                {
                    return true;
                }
            }
            return false;
        }
    } // namespace

    const std::vector<DungeonAftermathProfile>& DungeonAftermathRegistry::Profiles()
    {
        static const std::vector<DungeonAftermathProfile> kProfiles = {
            DungeonAftermathProfile{
                .aftermathKey = "barrow_cleared",
                .displayName = "Bleak Falls Barrow",
                .cellFormIds = {0x000133C6u, 0x000371DDu},
                .locationFormId = 0x0001926Cu,
                .nameTokens = {"BleakFallsBarrow", "Bleak Falls"},
                .unlockClawAndPuzzleDoors = true,
                .disarmTraps = true,
                .cullHostiles = true,
                .silenceWordWalls = true,
                .hostileCullPercent = 80
            },
            DungeonAftermathProfile{
                .aftermathKey = "ustengrav_horn",
                .displayName = "Ustengrav",
                .cellFormIds = {0x00015220u, 0x0005D692u},
                .locationFormId = 0x0001929Bu,
                .nameTokens = {"Ustengrav"},
                .unlockClawAndPuzzleDoors = true,
                .disarmTraps = true,
                .cullHostiles = true,
                .silenceWordWalls = true,
                .hostileCullPercent = 80
            },
            DungeonAftermathProfile{
                .aftermathKey = "sahloknir_mound",
                .displayName = "Kynesgrove Dragon Mound",
                .cellFormIds = {},
                .locationFormId = 0x00018A56u,
                .nameTokens = {"Kynesgrove"},
                .unlockClawAndPuzzleDoors = false,
                .disarmTraps = false,
                .cullHostiles = false,
                .silenceWordWalls = false,
                .hostileCullPercent = 0
            },
            DungeonAftermathProfile{
                .aftermathKey = "esbern_vault",
                .displayName = "Riften Ratway Vaults",
                .cellFormIds = {0x00043B32u},
                .locationFormId = 0x0001928Au,
                .nameTokens = {"RatwayVaults", "Ratway Vaults"},
                .unlockClawAndPuzzleDoors = true,
                .disarmTraps = true,
                .cullHostiles = true,
                .silenceWordWalls = false,
                .hostileCullPercent = 80
            },
            DungeonAftermathProfile{
                .aftermathKey = "alduins_wall",
                .displayName = "Karthspire & Sky Haven",
                .cellFormIds = {0x00035370u, 0x000161EEu},
                .locationFormId = 0x00019194u,
                .nameTokens = {"Karthspire", "SkyHaven", "Sky Haven"},
                .unlockClawAndPuzzleDoors = true,
                .disarmTraps = true,
                .cullHostiles = true,
                .silenceWordWalls = false,
                .hostileCullPercent = 80
            },
            DungeonAftermathProfile{
                .aftermathKey = "skuldafn_portal",
                .displayName = "Skuldafn Temple",
                .cellFormIds = {0x00021EDBu, 0x00021EDCu},
                .locationFormId = 0x00018E86u,
                .nameTokens = {"Skuldafn"},
                .unlockClawAndPuzzleDoors = true,
                .disarmTraps = true,
                .cullHostiles = true,
                .silenceWordWalls = true,
                .hostileCullPercent = 80
            }
        };
        return kProfiles;
    }

    std::optional<DungeonAftermathProfile> DungeonAftermathRegistry::FindProfileForCell(
        std::uint32_t a_cellFormId,
        std::uint32_t a_locationFormId,
        std::string_view a_cellEditorIdOrName,
        std::string_view a_locationName,
        const std::vector<std::string>& a_clearedAftermathKeys)
    {
        for (const auto& profile : Profiles())
        {
            const bool isCleared = std::find(a_clearedAftermathKeys.begin(),
                                             a_clearedAftermathKeys.end(),
                                             profile.aftermathKey) != a_clearedAftermathKeys.end();
            if (!isCleared)
            {
                continue;
            }

            if (a_cellFormId != 0u &&
                std::find(profile.cellFormIds.begin(), profile.cellFormIds.end(), a_cellFormId) !=
                    profile.cellFormIds.end())
            {
                return profile;
            }

            if (a_locationFormId != 0u && profile.locationFormId == a_locationFormId)
            {
                return profile;
            }

            for (const auto& tok : profile.nameTokens)
            {
                if (ContainsCaseInsensitive(a_cellEditorIdOrName, tok) ||
                    ContainsCaseInsensitive(a_locationName, tok))
                {
                    return profile;
                }
            }
        }
        return std::nullopt;
    }

    bool DungeonAftermathRegistry::IsAftermathKeyDungeon(std::string_view a_aftermathKey) noexcept
    {
        for (const auto& profile : Profiles())
        {
            if (profile.aftermathKey == a_aftermathKey)
            {
                return true;
            }
        }
        return false;
    }

    AftermathTargetKind DungeonAftermathRegistry::ClassifyReference(
        std::string_view a_editorId,
        std::string_view a_baseName,
        bool a_isDoor,
        bool a_isActivator,
        bool a_isHostileNpc,
        bool a_isWordWall) noexcept
    {
        if (a_isWordWall ||
            ContainsAnyToken(a_editorId, {"WordWallTrigger", "WordOfPower"}) ||
            (a_isActivator && ContainsAnyToken(a_editorId, {"WordWall"}) &&
             ContainsAnyToken(a_editorId, {"Trigger"})))
        {
            return AftermathTargetKind::WordWall;
        }

        if (a_isDoor &&
            ContainsAnyToken(a_editorId, {"Puzzle", "Claw", "Gate", "Portcullis", "Barred"}))
        {
            return AftermathTargetKind::ClawOrPuzzleDoor;
        }

        if (a_isActivator &&
            ContainsAnyToken(a_editorId, {"Trap", "SwingingBlade", "PressurePlate", "Tripwire", "Spike", "Dart", "Poison"}) )
        {
            return AftermathTargetKind::Trap;
        }
        if (a_isActivator &&
            ContainsAnyToken(a_baseName, {"Tripwire", "Pressure Plate", "Bear Trap"}))
        {
            return AftermathTargetKind::Trap;
        }

        if (a_isHostileNpc)
        {
            if (ContainsAnyToken(a_editorId, {"Draugr", "Bandit", "Skeleton", "Spider", "DragonPriest", "Necro", "Warlock", "Thalmor"}) ||
                ContainsAnyToken(a_baseName, {"Draugr", "Bandit", "Skeleton", "Spider", "Priest", "Necromancer", "Thalmor"}))
            {
                return AftermathTargetKind::DungeonHostile;
            }
        }

        return AftermathTargetKind::Ignore;
    }

    bool DungeonAftermathRegistry::ShouldCullHostileDeterministic(
        std::uint32_t a_actorFormId,
        std::uint8_t a_cullPercent) noexcept
    {
        if (a_cullPercent == 0)
        {
            return false;
        }
        if (a_cullPercent >= 100)
        {
            return true;
        }
        // Deterministic 32-bit mix so reloading/re-entering preserves the same aftermath pattern
        std::uint32_t h = a_actorFormId ^ 0x9E3779B9u;
        h ^= h >> 16;
        h *= 0x85EBCA6Bu;
        h ^= h >> 13;
        return (h % 100u) < static_cast<std::uint32_t>(a_cullPercent);
    }
} // namespace TrueBlood::Core
