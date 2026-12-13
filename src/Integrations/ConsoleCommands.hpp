#pragma once

namespace TrueBlood::Integrations
{
    class ConsoleCommands
    {
    public:
        static void Install() noexcept;
        [[nodiscard]] static bool IsInstalled() noexcept;
        static void LogStatusToLog() noexcept;
    };
} // namespace TrueBlood::Integrations
