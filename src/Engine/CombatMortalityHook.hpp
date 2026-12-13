#pragma once

namespace TrueBlood::Engine
{
    class CombatMortalityHook
    {
    public:
        static void Install() noexcept;
        [[nodiscard]] static bool IsInstalled() noexcept;
    };
} // namespace TrueBlood::Engine
