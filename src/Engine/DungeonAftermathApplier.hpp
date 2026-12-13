#pragma once

#include "PCH.h"

namespace TrueBlood::Engine
{
    class DungeonAftermathApplier
    {
    public:
        static DungeonAftermathApplier& Get();

        /// Applies persistent aftermath (unlocked puzzle/claw doors, disarmed traps,
        /// fallen draugr, silenced Word Walls) when entering a cell cleared off-screen.
        void ApplyToLoadedCell(RE::TESObjectCELL* a_cell);
    };
} // namespace TrueBlood::Engine
