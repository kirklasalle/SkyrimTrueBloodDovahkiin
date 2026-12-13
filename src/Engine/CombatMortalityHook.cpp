#include "Engine/CombatMortalityHook.hpp"

#include "Core/Types.hpp"
#include "Engine/RuntimeDriver.hpp"
#include "PCH.h"

#include <algorithm>
#include <string_view>

namespace TrueBlood::Engine
{
    namespace
    {
        bool g_installed{false};

        [[nodiscard]] bool IsDragonAttacker(RE::Actor* a_attacker) noexcept
        {
            if (!a_attacker)
            {
                return false;
            }
            if (auto* race = a_attacker->GetRace())
            {
                if (const char* edid = race->GetFormEditorID();
                    edid && std::string_view{edid}.find("Dragon") != std::string_view::npos)
                {
                    return true;
                }
            }
            return false;
        }

        struct PlayerHandleHealthDamageHook
        {
            static void Hook(RE::Actor* a_this, RE::Actor* a_attacker, float a_damage)
            {
                auto& driver = RuntimeDriver::Get();
                if (!a_this || !driver.IsEnabledFast() || driver.IsUninstallPreparedFast())
                {
                    _original(a_this, a_attacker, a_damage);
                    return;
                }

                const auto healthState = driver.SnapshotPlayerHealthState();
                if (healthState == Core::PlayerHealthState::Dead)
                {
                    _original(a_this, a_attacker, a_damage);
                    return;
                }

                if (healthState == Core::PlayerHealthState::Bleedout)
                {
                    // Prevent stray hits from bypassing the bleedout rescue window
                    return;
                }

                if (a_damage > 0.0f)
                {
                    if (auto* avo = a_this->AsActorValueOwner())
                    {
                        const float hp = avo->GetActorValue(RE::ActorValue::kHealth);
                        if (hp > 0.0f && a_damage >= hp - 1.0f)
                        {
                            const float clamped = std::max(0.0f, hp - 1.0f);
                            _original(a_this, a_attacker, clamped);
                            driver.OnPlayerLethalHitObserved();
                            return;
                        }
                    }
                }

                _original(a_this, a_attacker, a_damage);
            }

            static inline REL::Relocation<decltype(Hook)> _original;
        };

        struct CharacterHandleHealthDamageHook
        {
            static void Hook(RE::Actor* a_this, RE::Actor* a_attacker, float a_damage)
            {
                auto& driver = RuntimeDriver::Get();
                if (a_this &&
                    driver.IsEnabledFast() &&
                    !driver.IsUninstallPreparedFast() &&
                    a_this->GetFormID() == driver.DragonbornFormId() &&
                    a_damage > 0.0f)
                {
                    const bool dragonHit = IsDragonAttacker(a_attacker);
                    const double aerialDmg = dragonHit ? static_cast<double>(a_damage) : 0.0;
                    const std::uint32_t flankStagger = (!dragonHit && a_damage >= 25.0f) ? 1u : 0u;

                    if (auto* avo = a_this->AsActorValueOwner())
                    {
                        const float hp = avo->GetActorValue(RE::ActorValue::kHealth);
                        const float maxHp = avo->GetPermanentActorValue(RE::ActorValue::kHealth);
                        const std::uint32_t lowPotionBurn = (maxHp > 0.0f && hp < maxHp * 0.35f) ? 1u : 0u;
                        if (aerialDmg > 0.0 || flankStagger > 0u || lowPotionBurn > 0u)
                        {
                            driver.AccumulateDragonbornTelemetryLockFree(
                                aerialDmg, flankStagger, lowPotionBurn);
                        }

                        if (hp > 0.0f && a_damage >= hp - 5.0f)
                        {
                            const float clamped = std::max(0.0f, hp - 5.0f);
                            _original(a_this, a_attacker, clamped);
                            avo->RestoreActorValue(RE::ActorValue::kHealth, 35.0f);
                            if (driver.TryBeginDragonbornFall())
                            {
                                driver.SimulateDragonbornFall();
                            }
                            return;
                        }
                    }
                }

                _original(a_this, a_attacker, a_damage);
            }

            static inline REL::Relocation<decltype(Hook)> _original;
        };
        struct PlayerUpdateHook
        {
            static void Hook(RE::Actor* a_this, float a_delta)
            {
                _original(a_this, a_delta);

                auto& driver = RuntimeDriver::Get();
                if (!a_this || !driver.IsEnabledFast() || driver.IsUninstallPreparedFast())
                {
                    return;
                }
                if (auto* ui = RE::UI::GetSingleton(); ui && ui->GameIsPaused())
                {
                    return;
                }
                driver.OnRealTimeFrameDelta(a_delta);
            }

            static inline REL::Relocation<decltype(Hook)> _original;
        };
    } // namespace

    void CombatMortalityHook::Install() noexcept
    {
        if (g_installed)
        {
            return;
        }
        const std::size_t kHealthSlot = REL::Module::IsVR() ? 0x106u : 0x104u;
        const std::size_t kUpdateSlot = REL::Module::IsVR() ? 0x0AFu : 0x0ADu;

        REL::Relocation<std::uintptr_t> playerVtable{RE::VTABLE_PlayerCharacter[0]};
        PlayerHandleHealthDamageHook::_original =
            playerVtable.write_vfunc(kHealthSlot, PlayerHandleHealthDamageHook::Hook);
        PlayerUpdateHook::_original =
            playerVtable.write_vfunc(kUpdateSlot, PlayerUpdateHook::Hook);

        REL::Relocation<std::uintptr_t> charVtable{RE::VTABLE_Character[0]};
        CharacterHandleHealthDamageHook::_original =
            charVtable.write_vfunc(kHealthSlot, CharacterHandleHealthDamageHook::Hook);

        g_installed = true;
        logger::info("[TrueBlood] Installed CombatMortalityHook on HandleHealthDamage (0x{:X}) "
                     "& real-time PlayerCharacter::Update heartbeat (0x{:X}).",
                     kHealthSlot, kUpdateSlot);
    }

    bool CombatMortalityHook::IsInstalled() noexcept
    {
        return g_installed;
    }
} // namespace TrueBlood::Engine
