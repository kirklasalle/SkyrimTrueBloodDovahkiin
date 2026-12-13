#include "Engine/HudAndWordWallHook.hpp"

#include "Core/SaveStateReconciler.hpp"
#include "Engine/RuntimeDriver.hpp"
#include "PCH.h"

#include <string>

namespace TrueBlood::Engine
{
    namespace
    {
        bool g_installed{false};

        [[nodiscard]] RE::HUD_MESSAGE_TYPE NormalizeHudMsg(RE::HUD_MESSAGE_TYPE a_seType) noexcept
        {
#ifdef ENABLE_SKYRIM_VR
            return RE::GetHUDMessageType(a_seType);
#else
            return a_seType;
#endif
        }

        [[nodiscard]] bool IsSuppressedMainQuestId(RE::FormID a_formId) noexcept
        {
            for (const auto qid : Core::SaveStateReconciler::CanonicalMainQuestIds())
            {
                if (qid != Core::VanillaMQ::kMQ101 && qid == a_formId)
                {
                    return true;
                }
            }
            return false;
        }

        void QueueMortalHudNotification(std::string a_msg)
        {
            if (auto* tasks = SKSE::GetTaskInterface())
            {
                tasks->AddTask(
                    [msg = std::move(a_msg)]()
                    {
                        RE::SendHUDMessage::ShowHUDMessage(msg.c_str());
                    });
            }
        }

        struct ProcessMessageHook
        {
            static bool Hook(RE::HUDNotifications* a_this, RE::UIMessage* a_message)
            {
                const auto& driver = RuntimeDriver::Get();
                if (!driver.IsEnabledFast() || driver.IsUninstallPreparedFast())
                {
                    return _original(a_this, a_message);
                }

                if (a_message &&
                    a_message->type == RE::UI_MESSAGE_TYPE::kUpdate &&
                    a_message->data)
                {
                    auto* hudData = skyrim_cast<RE::HUDData*>(a_message->data);
                    if (!hudData)
                    {
                        return _original(a_this, a_message);
                    }
                    const auto msgType = hudData->type.get();

                    if (msgType == NormalizeHudMsg(RE::HUD_MESSAGE_TYPE::kWordOfPowerLearned))
                    {
                        std::string wordLabel;
                        if (hudData->wordOfPower)
                        {
                            // Clear kKnown flag so the mortal player never learns the Shout word
                            hudData->wordOfPower->formFlags &= ~RE::TESForm::RecordFlags::kKnown;
                            if (const char* nm = hudData->wordOfPower->GetName(); nm && *nm)
                            {
                                wordLabel = nm;
                            }
                            else if (!hudData->wordOfPower->translation.empty())
                            {
                                wordLabel = hudData->wordOfPower->translation.c_str();
                            }
                        }

                        std::string locName = "Ancient Word Wall";
                        if (auto* player = RE::PlayerCharacter::GetSingleton())
                        {
                            if (auto* loc = player->GetCurrentLocation())
                            {
                                if (const char* lnm = loc->GetName(); lnm && *lnm)
                                {
                                    locName = lnm;
                                }
                            }
                        }

                        RuntimeDriver::Get().OnWordWallSuppressedFromEngine(
                            wordLabel, locName, "Skyrim");
                        QueueMortalHudNotification(
                            "Word Wall charted in Tracker's Ledger.");
                        logger::info("[TrueBlood::WordWall] Suppressed Word Wall ('{}' at '{}') "
                                     "for mortal player.",
                                     wordLabel, locName);
                        return true;
                    }

                    if (msgType == NormalizeHudMsg(RE::HUD_MESSAGE_TYPE::kDragonSoulAbsorbed))
                    {
                        if (!driver.PreserveExistingPlayerShoutsFast())
                        {
                            if (auto* player = RE::PlayerCharacter::GetSingleton())
                            {
                                if (auto* avo = player->AsActorValueOwner())
                                {
                                    avo->SetActorValue(RE::ActorValue::kDragonSouls, 0.0f);
                                }
                            }
                        }
                        logger::info("[TrueBlood::Soul] Suppressed vanilla Dragon Soul HUD banner "
                                     "on mortal player (preserveExisting={}).",
                                     driver.PreserveExistingPlayerShoutsFast());
                        return true;
                    }

                    if (hudData->quest && IsSuppressedMainQuestId(hudData->quest->GetFormID()) &&
                        (msgType == NormalizeHudMsg(RE::HUD_MESSAGE_TYPE::kQuestStarted) ||
                         msgType == NormalizeHudMsg(RE::HUD_MESSAGE_TYPE::kQuestComplete) ||
                         msgType == NormalizeHudMsg(RE::HUD_MESSAGE_TYPE::kObjectiveStarted) ||
                         msgType == NormalizeHudMsg(RE::HUD_MESSAGE_TYPE::kObjectiveComplete)))
                    {
                        logger::debug("[TrueBlood::MQ] Swallowed vanilla Main Quest HUD banner ({:#x}).",
                                      hudData->quest->GetFormID());
                        return true;
                    }
                }

                return _original(a_this, a_message);
            }

            static inline REL::Relocation<decltype(Hook)> _original;
        };
    } // namespace

    void HudAndWordWallHook::Install() noexcept
    {
        if (g_installed)
        {
            return;
        }
        REL::Relocation<std::uintptr_t> vtable{RE::VTABLE_HUDNotifications[0]};
        constexpr std::size_t kProcessMessageSlot = 0x02;
        ProcessMessageHook::_original =
            vtable.write_vfunc(kProcessMessageSlot, ProcessMessageHook::Hook);
        g_installed = true;
        logger::info("[TrueBlood] Installed HUDNotifications::ProcessMessage hook "
                     "(Word Wall suppression + Soul/MQ HUD isolation).");
    }

    bool HudAndWordWallHook::IsInstalled() noexcept
    {
        return g_installed;
    }
} // namespace TrueBlood::Engine
