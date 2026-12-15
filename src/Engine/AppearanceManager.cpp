#include "Engine/AppearanceManager.hpp"

#include "Core/JsonLite.hpp"
#include "Engine/PluginForms.hpp"
#include "Engine/RuntimeDriver.hpp"
#include "PCH.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace TrueBlood::Engine
{
    namespace
    {
        [[nodiscard]] SavedFormRef MakeSavedFormRef(const RE::TESForm* a_form)
        {
            SavedFormRef ref{};
            if (!a_form)
            {
                return ref;
            }
            if (const auto* file = a_form->GetFile(0))
            {
                ref.plugin = file->fileName;
                ref.localId = a_form->GetLocalFormID();
            }
            else
            {
                ref.plugin = "";
                ref.localId = a_form->GetFormID();
            }
            return ref;
        }

        template <typename T>
        [[nodiscard]] T* ResolveSavedForm(const SavedFormRef& a_ref)
        {
            if (a_ref.localId == 0u)
            {
                return nullptr;
            }
            if (!a_ref.plugin.empty())
            {
                if (auto* handler = RE::TESDataHandler::GetSingleton())
                {
                    if (auto* f = handler->LookupForm<T>(a_ref.localId, a_ref.plugin))
                    {
                        return f;
                    }
                }
            }
            return RE::TESForm::LookupByID<T>(a_ref.localId);
        }

        [[nodiscard]] std::uint32_t PackColor(const RE::Color& a_c) noexcept
        {
            return (static_cast<std::uint32_t>(a_c.red)) |
                   (static_cast<std::uint32_t>(a_c.green) << 8u) |
                   (static_cast<std::uint32_t>(a_c.blue) << 16u) |
                   (static_cast<std::uint32_t>(a_c.alpha) << 24u);
        }

        [[nodiscard]] RE::Color UnpackColor(std::uint32_t a_rgba) noexcept
        {
            return RE::Color{
                static_cast<std::uint8_t>(a_rgba & 0xFFu),
                static_cast<std::uint8_t>((a_rgba >> 8u) & 0xFFu),
                static_cast<std::uint8_t>((a_rgba >> 16u) & 0xFFu),
                static_cast<std::uint8_t>((a_rgba >> 24u) & 0xFFu)
            };
        }

        [[nodiscard]] std::string EscapeJson(std::string_view a_s)
        {
            std::string out;
            out.reserve(a_s.size() + 8u);
            for (const unsigned char ch : a_s)
            {
                if (ch == '\\' || ch == '"')
                {
                    out.push_back('\\');
                    out.push_back(static_cast<char>(ch));
                }
                else if (ch < 0x20u)
                {
                    char esc[8]{};
                    std::snprintf(esc, sizeof(esc), "\\u%04x", static_cast<unsigned>(ch));
                    out.append(esc);
                }
                else
                {
                    out.push_back(static_cast<char>(ch));
                }
            }
            return out;
        }

        [[nodiscard]] SavedFormRef ReadFormRefJson(const Core::JsonValue* a_val)
        {
            SavedFormRef ref{};
            if (!a_val || !a_val->IsObject())
            {
                return ref;
            }
            if (const auto* p = a_val->Find("plugin"); p && p->IsString())
            {
                ref.plugin = p->AsString();
            }
            if (const auto* id = a_val->Find("localId"); id && id->IsNumber())
            {
                ref.localId = static_cast<std::uint32_t>(std::max<std::int64_t>(0, id->AsInt(0)));
            }
            return ref;
        }
    } // namespace

    AppearanceManager& AppearanceManager::Get()
    {
        static AppearanceManager instance;
        return instance;
    }

    std::filesystem::path AppearanceManager::AppearanceJsonPath()
    {
        return RuntimeDriver::PluginsRootDir() / "TrueBloodDovahkiin" /
               "DragonbornAppearance.json";
    }

    bool AppearanceManager::HasSavedAppearance() const noexcept
    {
        std::error_code ec;
        return std::filesystem::exists(AppearanceJsonPath(), ec);
    }

    void AppearanceManager::ResetSession()
    {
        std::lock_guard lock(_mutex);
        _sculptSessionActive = false;
        _playerBackup.reset();
    }

    bool AppearanceManager::CaptureFromNpc(const RE::TESNPC* a_npc,
                                           DragonbornAppearancePreset& a_out) const
    {
        if (!a_npc)
        {
            return false;
        }
        const auto* src = a_npc->GetRootFaceNPC();
        if (!src)
        {
            src = a_npc;
        }

        a_out = DragonbornAppearancePreset{};
        a_out.valid = true;
        a_out.female = src->IsFemale();
        a_out.weight = std::isfinite(src->weight) ? std::clamp(src->weight, 0.0f, 100.0f) : 50.0f;
        a_out.height = std::isfinite(src->height) ? std::clamp(src->height, 0.5f, 1.5f) : 1.0f;
        a_out.bodyTintRgba = PackColor(src->bodyTintColor);
        if (const char* nm = a_npc->GetFullName(); nm && *nm)
        {
            a_out.fullName = nm;
        }
        a_out.race = MakeSavedFormRef(src->race);

        if (src->headRelatedData)
        {
            a_out.hairColor = MakeSavedFormRef(src->headRelatedData->hairColor);
            a_out.faceDetails = MakeSavedFormRef(src->headRelatedData->faceDetails);
        }

        if (src->headParts && src->numHeadParts > 0)
        {
            for (std::int8_t i = 0; i < src->numHeadParts; ++i)
            {
                if (src->headParts[i])
                {
                    a_out.headParts.push_back(MakeSavedFormRef(src->headParts[i]));
                }
            }
        }

        if (src->faceData)
        {
            a_out.faceMorphs.assign(
                src->faceData->morphs,
                src->faceData->morphs + RE::TESNPC::FaceData::Morphs::kTotal);
            a_out.faceParts.assign(
                src->faceData->parts,
                src->faceData->parts + RE::TESNPC::FaceData::Parts::kTotal);
        }

        if (src->tintLayers)
        {
            for (const auto* layer : *src->tintLayers)
            {
                if (layer)
                {
                    a_out.tintLayers.push_back(SavedTintLayer{
                        .rgba = PackColor(layer->tintColor),
                        .index = layer->tintIndex,
                        .preset = layer->preset,
                        .interpolation = layer->interpolationValue
                    });
                }
            }
        }
        return true;
    }

    bool AppearanceManager::ApplyPresetToNpc(const DragonbornAppearancePreset& a_preset,
                                             RE::TESNPC* a_targetBase,
                                             RE::Actor* a_liveActor) const
    {
        if (!a_preset.valid || !a_targetBase)
        {
            return false;
        }

        // Preserve explicit voice type before detaching template traits override
        auto* preservedVoice = a_targetBase->GetObjectVoiceType();
        a_targetBase->actorData.templateUseFlags.reset(RE::ACTOR_BASE_DATA::TEMPLATE_USE_FLAG::kTraits);
        a_targetBase->faceNPC = nullptr;
        if (preservedVoice && !a_targetBase->GetObjectVoiceType())
        {
            a_targetBase->SetObjectVoiceType(preservedVoice);
        }

        if (a_preset.female)
        {
            a_targetBase->actorData.actorBaseFlags.set(RE::ACTOR_BASE_DATA::Flag::kFemale);
        }
        else
        {
            a_targetBase->actorData.actorBaseFlags.reset(RE::ACTOR_BASE_DATA::Flag::kFemale);
        }

        if (auto* r = ResolveSavedForm<RE::TESRace>(a_preset.race))
        {
            a_targetBase->race = r;
        }

        a_targetBase->weight =
            std::isfinite(a_preset.weight) ? std::clamp(a_preset.weight, 0.0f, 100.0f) : 50.0f;
        a_targetBase->height =
            std::isfinite(a_preset.height) ? std::clamp(a_preset.height, 0.5f, 1.5f) : 1.0f;
        a_targetBase->bodyTintColor = UnpackColor(a_preset.bodyTintRgba);

        if (auto* hc = ResolveSavedForm<RE::BGSColorForm>(a_preset.hairColor))
        {
            a_targetBase->SetHairColor(hc);
        }
        if (auto* ft = ResolveSavedForm<RE::BGSTextureSet>(a_preset.faceDetails))
        {
            a_targetBase->SetFaceTexture(ft);
        }

        for (const auto& hpRef : a_preset.headParts)
        {
            if (auto* hp = ResolveSavedForm<RE::BGSHeadPart>(hpRef))
            {
                a_targetBase->ChangeHeadPart(hp);
            }
        }

        if (!a_preset.faceMorphs.empty() && !a_preset.faceParts.empty())
        {
            if (!a_targetBase->faceData)
            {
                a_targetBase->faceData = RE::calloc<RE::TESNPC::FaceData>(1);
            }
            if (a_targetBase->faceData)
            {
                const std::size_t mCount = std::min<std::size_t>(
                    a_preset.faceMorphs.size(), RE::TESNPC::FaceData::Morphs::kTotal);
                for (std::size_t i = 0; i < mCount; ++i)
                {
                    const float m = a_preset.faceMorphs[i];
                    a_targetBase->faceData->morphs[i] =
                        std::isfinite(m) ? std::clamp(m, -5.0f, 5.0f) : 0.0f;
                }
                const std::size_t pCount = std::min<std::size_t>(
                    a_preset.faceParts.size(), RE::TESNPC::FaceData::Parts::kTotal);
                for (std::size_t i = 0; i < pCount; ++i)
                {
                    a_targetBase->faceData->parts[i] = a_preset.faceParts[i];
                }
            }
        }

        if (!a_preset.tintLayers.empty())
        {
            if (!a_targetBase->tintLayers)
            {
                a_targetBase->tintLayers = RE::calloc<RE::BSTArray<RE::TESNPC::Layer*>>(1);
            }
            if (a_targetBase->tintLayers)
            {
                for (auto* oldLayer : *a_targetBase->tintLayers)
                {
                    if (oldLayer)
                    {
                        RE::free(oldLayer);
                    }
                }
                a_targetBase->tintLayers->clear();
                for (const auto& tl : a_preset.tintLayers)
                {
                    auto* layer = RE::calloc<RE::TESNPC::Layer>(1);
                    if (layer)
                    {
                        layer->tintColor = UnpackColor(tl.rgba);
                        layer->tintIndex = tl.index;
                        layer->preset = tl.preset;
                        layer->interpolationValue = tl.interpolation;
                        a_targetBase->tintLayers->push_back(layer);
                    }
                }
            }
        }

        if (a_liveActor && a_liveActor->Is3DLoaded())
        {
            a_liveActor->DoReset3D(true);
            a_liveActor->Update3DModel();
        }
        return true;
    }

    bool AppearanceManager::SavePresetToFile(const DragonbornAppearancePreset& a_preset) const
    {
        try
        {
            const auto path = AppearanceJsonPath();
            std::error_code ec;
            if (path.has_parent_path())
            {
                std::filesystem::create_directories(path.parent_path(), ec);
            }
            std::ofstream out(path, std::ios::trunc);
            if (!out.is_open())
            {
                return false;
            }

            auto writeRef = [&out](const SavedFormRef& r) {
                out << "{\"plugin\":\"" << EscapeJson(r.plugin) << "\",\"localId\":" << r.localId << "}";
            };

            out << std::fixed << std::setprecision(4);
            out << "{\n"
                << "  \"schemaVersion\": 1,\n"
                << "  \"female\": " << (a_preset.female ? "true" : "false") << ",\n"
                << "  \"weight\": " << a_preset.weight << ",\n"
                << "  \"height\": " << a_preset.height << ",\n"
                << "  \"bodyTintRgba\": " << a_preset.bodyTintRgba << ",\n"
                << "  \"race\": ";
            writeRef(a_preset.race);
            out << ",\n  \"hairColor\": ";
            writeRef(a_preset.hairColor);
            out << ",\n  \"faceDetails\": ";
            writeRef(a_preset.faceDetails);
            out << ",\n  \"headParts\": [";
            for (std::size_t i = 0; i < a_preset.headParts.size(); ++i)
            {
                if (i > 0)
                {
                    out << ", ";
                }
                writeRef(a_preset.headParts[i]);
            }
            out << "],\n  \"faceMorphs\": [";
            for (std::size_t i = 0; i < a_preset.faceMorphs.size(); ++i)
            {
                if (i > 0)
                {
                    out << ", ";
                }
                out << a_preset.faceMorphs[i];
            }
            out << "],\n  \"faceParts\": [";
            for (std::size_t i = 0; i < a_preset.faceParts.size(); ++i)
            {
                if (i > 0)
                {
                    out << ", ";
                }
                out << a_preset.faceParts[i];
            }
            out << "],\n  \"tintLayers\": [";
            for (std::size_t i = 0; i < a_preset.tintLayers.size(); ++i)
            {
                if (i > 0)
                {
                    out << ", ";
                }
                const auto& t = a_preset.tintLayers[i];
                out << "{\"rgba\":" << t.rgba << ",\"index\":" << t.index
                    << ",\"preset\":" << t.preset << ",\"interp\":" << t.interpolation << "}";
            }
            out << "]\n}\n";
            return out.good();
        }
        catch (...)
        {
            return false;
        }
    }

    bool AppearanceManager::LoadPresetFromFile(DragonbornAppearancePreset& a_out) const
    {
        try
        {
            Core::JsonValue root;
            if (!Core::LoadJsonFile(AppearanceJsonPath(), root) || !root.IsObject())
            {
                return false;
            }
            a_out = DragonbornAppearancePreset{};
            a_out.valid = true;
            if (const auto* f = root.Find("female"); f && f->IsBool())
            {
                a_out.female = f->AsBool();
            }
            if (const auto* w = root.Find("weight"); w && w->IsNumber())
            {
                const double dv = w->AsDouble(50.0);
                a_out.weight = std::isfinite(dv)
                                   ? static_cast<float>(std::clamp(dv, 0.0, 100.0))
                                   : 50.0f;
            }
            if (const auto* h = root.Find("height"); h && h->IsNumber())
            {
                const double dh = h->AsDouble(1.0);
                a_out.height = std::isfinite(dh)
                                   ? static_cast<float>(std::clamp(dh, 0.5, 1.5))
                                   : 1.0f;
            }
            if (const auto* bt = root.Find("bodyTintRgba"); bt && bt->IsNumber())
            {
                a_out.bodyTintRgba = static_cast<std::uint32_t>(std::max<std::int64_t>(0, bt->AsInt(0)));
            }
            a_out.race = ReadFormRefJson(root.Find("race"));
            a_out.hairColor = ReadFormRefJson(root.Find("hairColor"));
            a_out.faceDetails = ReadFormRefJson(root.Find("faceDetails"));

            if (const auto* hps = root.Find("headParts"); hps)
            {
                if (const auto* arr = hps->AsArray())
                {
                    for (const auto& item : *arr)
                    {
                        a_out.headParts.push_back(ReadFormRefJson(&item));
                    }
                }
            }
            if (const auto* fm = root.Find("faceMorphs"); fm)
            {
                if (const auto* arr = fm->AsArray())
                {
                    for (const auto& item : *arr)
                    {
                        if (item.IsNumber())
                        {
                            const double dm = item.AsDouble(0.0);
                            a_out.faceMorphs.push_back(
                                std::isfinite(dm) ? static_cast<float>(std::clamp(dm, -5.0, 5.0)) : 0.0f);
                        }
                    }
                }
            }
            if (const auto* fp = root.Find("faceParts"); fp)
            {
                if (const auto* arr = fp->AsArray())
                {
                    for (const auto& item : *arr)
                    {
                        if (item.IsNumber())
                        {
                            a_out.faceParts.push_back(static_cast<std::int32_t>(item.AsInt(0)));
                        }
                    }
                }
            }
            if (const auto* tls = root.Find("tintLayers"); tls)
            {
                if (const auto* arr = tls->AsArray())
                {
                    for (const auto& item : *arr)
                    {
                        if (!item.IsObject())
                        {
                            continue;
                        }
                        SavedTintLayer tl{};
                        if (const auto* c = item.Find("rgba"); c && c->IsNumber())
                        {
                            tl.rgba = static_cast<std::uint32_t>(
                                std::max<std::int64_t>(0, c->AsInt(0)));
                        }
                        if (const auto* idx = item.Find("index"); idx && idx->IsNumber())
                        {
                            tl.index = static_cast<std::uint16_t>(
                                std::clamp<std::int64_t>(idx->AsInt(0), 0, 65535));
                        }
                        if (const auto* pre = item.Find("preset"); pre && pre->IsNumber())
                        {
                            tl.preset = static_cast<std::uint16_t>(
                                std::clamp<std::int64_t>(pre->AsInt(0), 0, 65535));
                        }
                        if (const auto* interp = item.Find("interp"); interp && interp->IsNumber())
                        {
                            tl.interpolation = static_cast<std::uint16_t>(
                                std::clamp<std::int64_t>(interp->AsInt(0), 0, 65535));
                        }
                        a_out.tintLayers.push_back(tl);
                    }
                }
            }
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    void AppearanceManager::LoadAndApplyOnStartup()
    {
        DragonbornAppearancePreset preset;
        if (!LoadPresetFromFile(preset) || !preset.valid)
        {
            return;
        }
        auto* dbBase = PluginForms::Get().DragonbornBase();
        if (!dbBase)
        {
            return;
        }
        const auto dbRefId = RuntimeDriver::Get().DragonbornFormId();
        auto* dbActor = dbRefId ? RE::TESForm::LookupByID<RE::Actor>(dbRefId) : nullptr;
        if (ApplyPresetToNpc(preset, dbBase, dbActor))
        {
            logger::info("[TrueBlood::Appearance] Applied saved custom Dragonborn appearance from {}.",
                         AppearanceJsonPath().string());
        }
    }

    bool AppearanceManager::BeginSculptSession()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player || !player->GetActorBase())
        {
            return false;
        }
        DragonbornAppearancePreset backup{};
        if (!CaptureFromNpc(player->GetActorBase(), backup))
        {
            return false;
        }
        {
            std::lock_guard lock(_mutex);
            _playerBackup = std::move(backup);
            _sculptSessionActive = true;
        }

        // Pre-seed RaceSexMenu with Hrolfrik's existing custom/base appearance
        DragonbornAppearancePreset existing{};
        if (LoadPresetFromFile(existing) && existing.valid)
        {
            (void)ApplyPresetToNpc(existing, player->GetActorBase(), player);
        }
        else if (auto* dbBase = PluginForms::Get().DragonbornBase())
        {
            DragonbornAppearancePreset dbPreset{};
            if (CaptureFromNpc(dbBase, dbPreset))
            {
                (void)ApplyPresetToNpc(dbPreset, player->GetActorBase(), player);
            }
        }

        if (auto* uiQueue = RE::UIMessageQueue::GetSingleton())
        {
            if (auto* ui = RE::UI::GetSingleton(); ui && ui->IsMenuOpen(RE::Console::MENU_NAME))
            {
                uiQueue->AddMessage(RE::Console::MENU_NAME, RE::UI_MESSAGE_TYPE::kHide, nullptr);
            }

            const auto epoch = RuntimeDriver::Get().SessionEpoch();
            if (auto* tasks = SKSE::GetTaskInterface())
            {
                tasks->AddTask([epoch]() {
                    if (epoch != RuntimeDriver::Get().SessionEpoch())
                    {
                        return;
                    }
                    if (auto* q = RE::UIMessageQueue::GetSingleton())
                    {
                        q->AddMessage(RE::RaceSexMenu::MENU_NAME, RE::UI_MESSAGE_TYPE::kShow, nullptr);
                    }
                });
            }
            else
            {
                uiQueue->AddMessage(RE::RaceSexMenu::MENU_NAME, RE::UI_MESSAGE_TYPE::kShow, nullptr);
            }
            RE::SendHUDMessage::ShowHUDMessage(
                "Sculpting Hrolfrik Storm-Blade! Finish RaceMenu to save permanently.");
            return true;
        }
        std::lock_guard lock(_mutex);
        _sculptSessionActive = false;
        _playerBackup.reset();
        return false;
    }

    void AppearanceManager::OnRaceSexMenuClosed()
    {
        std::optional<DragonbornAppearancePreset> backupOpt;
        {
            std::lock_guard lock(_mutex);
            if (!_sculptSessionActive)
            {
                return;
            }
            _sculptSessionActive = false;
            backupOpt = std::move(_playerBackup);
            _playerBackup.reset();
        }

        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* dbBase = PluginForms::Get().DragonbornBase();
        if (player && player->GetActorBase() && dbBase)
        {
            DragonbornAppearancePreset sculpted{};
            if (CaptureFromNpc(player->GetActorBase(), sculpted) && SavePresetToFile(sculpted))
            {
                const auto dbRefId = RuntimeDriver::Get().DragonbornFormId();
                auto* dbActor = dbRefId ? RE::TESForm::LookupByID<RE::Actor>(dbRefId) : nullptr;
                (void)ApplyPresetToNpc(sculpted, dbBase, dbActor);
                RE::SendHUDMessage::ShowHUDMessage(
                    "Saved permanent Dragonborn appearance to DragonbornAppearance.json!");
                logger::info("[TrueBlood::Appearance] Saved sculpted Dragonborn appearance ({}).",
                             AppearanceJsonPath().string());
            }
            if (backupOpt.has_value())
            {
                (void)ApplyPresetToNpc(*backupOpt, player->GetActorBase(), player);
                if (!backupOpt->fullName.empty())
                {
                    player->GetActorBase()->fullName = backupOpt->fullName.c_str();
                    (void)player->SetDisplayName(backupOpt->fullName.c_str(), true);
                }
            }
        }
    }

    bool AppearanceManager::SaveCurrentPlayerAsDragonborn()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* dbBase = PluginForms::Get().DragonbornBase();
        if (!player || !player->GetActorBase() || !dbBase)
        {
            return false;
        }
        DragonbornAppearancePreset preset{};
        if (!CaptureFromNpc(player->GetActorBase(), preset) || !SavePresetToFile(preset))
        {
            return false;
        }
        const auto dbRefId = RuntimeDriver::Get().DragonbornFormId();
        auto* dbActor = dbRefId ? RE::TESForm::LookupByID<RE::Actor>(dbRefId) : nullptr;
        (void)ApplyPresetToNpc(preset, dbBase, dbActor);
        RE::SendHUDMessage::ShowHUDMessage(
            "Copied your current look permanently to the Dragonborn!");
        return true;
    }

    bool AppearanceManager::ResetSavedAppearance()
    {
        std::error_code ec;
        const bool removed = std::filesystem::remove(AppearanceJsonPath(), ec);
        RE::SendHUDMessage::ShowHUDMessage(
            removed ? "Cleared custom Dragonborn appearance (takes full effect on game restart)."
                    : "No custom Dragonborn appearance saved.");
        return removed;
    }
} // namespace TrueBlood::Engine
