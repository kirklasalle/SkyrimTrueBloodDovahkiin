#include "Engine/SkseCoSave.hpp"

#include "Core/CoSaveCodec.hpp"
#include "Engine/RuntimeDriver.hpp"
#include "PCH.h"

namespace TrueBlood::Engine
{
    namespace
    {
        void OnSave(SKSE::SerializationInterface* a_intfc)
        {
            if (!a_intfc)
            {
                return;
            }

            const auto state = RuntimeDriver::Get().SnapshotPersistentState();

            auto writeChunk = [a_intfc](std::uint32_t a_tag,
                                        const std::vector<std::uint8_t>& a_bytes,
                                        const char* a_label)
            {
                if (a_bytes.empty())
                {
                    return;
                }
                if (!a_intfc->WriteRecord(a_tag, Core::CoSaveCodec::kSerializationVersion,
                                          a_bytes.data(),
                                          static_cast<std::uint32_t>(a_bytes.size())))
                {
                    logger::error("[TrueBlood] Failed to write {} co-save chunk.", a_label);
                }
            };

            writeChunk(Core::CoSaveCodec::kTagCampaign,
                       Core::CoSaveCodec::EncodeCampaign(state), "TBDM");
            writeChunk(Core::CoSaveCodec::kTagRoster,
                       Core::CoSaveCodec::EncodeRoster(state), "TBDR");
            writeChunk(Core::CoSaveCodec::kTagMortality,
                       Core::CoSaveCodec::EncodeMortality(state), "TBDO");
            writeChunk(Core::CoSaveCodec::kTagIntel,
                       Core::CoSaveCodec::EncodeIntel(state), "TBDI");

            logger::info("[TrueBlood] Co-Save written (node={}, day={:.2f}, roster={}/{}).",
                         state.currentNodeIndex, state.clock.gameDaysPassed,
                         state.maxUnlockedSlots, 4);
        }

        void OnLoad(SKSE::SerializationInterface* a_intfc)
        {
            if (!a_intfc)
            {
                return;
            }

            Core::PersistentState state{};
            RuntimeDriver::Get().InitializeFreshState(state);

            std::uint32_t type = 0;
            std::uint32_t version = 0;
            std::uint32_t length = 0;

            bool anyLoaded = false;
            while (a_intfc->GetNextRecordInfo(type, version, length))
            {
                if (version < 1u || version > Core::CoSaveCodec::kSerializationVersion ||
                    length == 0 ||
                    length > Core::CoSaveCodec::kMaxRecordBytes)
                {
                    logger::warn("[TrueBlood] Skipping unsupported/invalid co-save record "
                                 "(type={:#x}, ver={}, len={}).",
                                 type, version, length);
                    continue;
                }

                std::vector<std::uint8_t> buf(length);
                if (!a_intfc->ReadRecordData(buf.data(), length))
                {
                    logger::error("[TrueBlood] Failed reading co-save chunk {:#x}.", type);
                    continue;
                }

                bool ok = false;
                if (type == Core::CoSaveCodec::kTagCampaign)
                {
                    ok = Core::CoSaveCodec::DecodeCampaign(buf, state, version);
                    if (ok && state.dragonbornRefFormId != 0u)
                    {
                        RE::FormID resolved = 0u;
                        if (a_intfc->ResolveFormID(state.dragonbornRefFormId, resolved))
                        {
                            state.dragonbornRefFormId = resolved;
                        }
                        else
                        {
                            state.dragonbornRefFormId = 0u;
                        }
                    }
                    if (ok && state.mirmulnirRefFormId != 0u)
                    {
                        RE::FormID resolved = 0u;
                        if (a_intfc->ResolveFormID(state.mirmulnirRefFormId, resolved))
                        {
                            state.mirmulnirRefFormId = resolved;
                        }
                        else
                        {
                            state.mirmulnirRefFormId = 0u;
                        }
                    }
                    if (ok && !state.appliedAftermathCellIds.empty())
                    {
                        std::vector<std::uint32_t> resolvedCells;
                        resolvedCells.reserve(state.appliedAftermathCellIds.size());
                        for (const auto cid : state.appliedAftermathCellIds)
                        {
                            RE::FormID resolved = 0u;
                            if (a_intfc->ResolveFormID(cid, resolved) && resolved != 0u)
                            {
                                resolvedCells.push_back(resolved);
                            }
                        }
                        state.appliedAftermathCellIds = std::move(resolvedCells);
                    }
                    if (ok && !state.silencedWordWallRefIds.empty())
                    {
                        std::vector<std::uint32_t> resolvedWalls;
                        resolvedWalls.reserve(state.silencedWordWallRefIds.size());
                        for (const auto wid : state.silencedWordWallRefIds)
                        {
                            RE::FormID resolved = 0u;
                            if (a_intfc->ResolveFormID(wid, resolved) && resolved != 0u)
                            {
                                resolvedWalls.push_back(resolved);
                            }
                        }
                        state.silencedWordWallRefIds = std::move(resolvedWalls);
                    }
                    auto resolveOptRef = [a_intfc](std::uint32_t& a_id) {
                        if (a_id == 0u)
                        {
                            return;
                        }
                        RE::FormID resolved = 0u;
                        if (a_intfc->ResolveFormID(a_id, resolved))
                        {
                            a_id = resolved;
                        }
                        else
                        {
                            a_id = 0u;
                        }
                    };
                    if (ok)
                    {
                        resolveOptRef(state.campFireRefFormId);
                        resolveOptRef(state.campBedrollRefFormId);
                        resolveOptRef(state.lastKnownSighting.markerRefFormId);
                    }
                }
                else if (type == Core::CoSaveCodec::kTagRoster)
                {
                    ok = Core::CoSaveCodec::DecodeRoster(buf, state, version);
                    if (ok)
                    {
                        for (auto& slot : state.slots)
                        {
                            if (slot.occupied && !slot.isPlayer && slot.actorFormId != 0u)
                            {
                                RE::FormID resolved = 0u;
                                if (a_intfc->ResolveFormID(slot.actorFormId, resolved))
                                {
                                    slot.actorFormId = resolved;
                                }
                                else
                                {
                                    slot.actorFormId = 0u;
                                }
                            }
                        }
                    }
                }
                else if (type == Core::CoSaveCodec::kTagMortality)
                {
                    ok = Core::CoSaveCodec::DecodeMortality(buf, state);
                }
                else if (type == Core::CoSaveCodec::kTagIntel)
                {
                    ok = Core::CoSaveCodec::DecodeIntel(buf, state);
                }
                else
                {
                    logger::warn("[TrueBlood] Ignoring unknown co-save chunk {:#x}.", type);
                    continue;
                }

                if (ok)
                {
                    anyLoaded = true;
                }
                else
                {
                    logger::warn("[TrueBlood] Corrupt co-save chunk {:#x} ignored.", type);
                }
            }

            if (anyLoaded)
            {
                RuntimeDriver::Get().MarkCoSaveLoaded(true);
                RuntimeDriver::Get().RestorePersistentState(state);
                logger::info("[TrueBlood] Co-Save restored (node={}, day={:.2f}).",
                             state.currentNodeIndex, state.clock.gameDaysPassed);
            }
        }

        void OnRevert(SKSE::SerializationInterface*)
        {
            RuntimeDriver::Get().ResetSession();
        }
    } // namespace

    void SkseCoSave::Register()
    {
        auto* ser = SKSE::GetSerializationInterface();
        if (!ser)
        {
            logger::error("[TrueBlood] SKSE SerializationInterface unavailable.");
            return;
        }
        ser->SetUniqueID(Core::CoSaveCodec::kPluginUid);
        ser->SetSaveCallback(OnSave);
        ser->SetLoadCallback(OnLoad);
        ser->SetRevertCallback(OnRevert);
        logger::info("[TrueBlood] Registered SKSE Co-Save ('TBDV').");
    }
} // namespace TrueBlood::Engine
