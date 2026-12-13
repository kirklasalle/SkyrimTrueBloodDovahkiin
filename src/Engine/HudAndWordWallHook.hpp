#pragma once

namespace TrueBlood::Engine
{
    class HudAndWordWallHook
    {
    public:
        static void Install() noexcept;
        [[nodiscard]] static bool IsInstalled() noexcept;
    };
} // namespace TrueBlood::Engine
