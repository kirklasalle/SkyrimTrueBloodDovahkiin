#pragma once

#include "Core/Types.hpp"

#include <cstdint>
#include <vector>

namespace TrueBlood::Core
{
    class CoSaveCodec
    {
    public:
        static constexpr std::uint32_t kPluginUid = 0x54424456u;     // 'TBDV'
        static constexpr std::uint32_t kTagCampaign = 0x5442444Du;   // 'TBDM'
        static constexpr std::uint32_t kTagRoster = 0x54424452u;     // 'TBDR'
        static constexpr std::uint32_t kTagMortality = 0x5442444Fu;  // 'TBDO'
        static constexpr std::uint32_t kTagIntel = 0x54424449u;      // 'TBDI'
        static constexpr std::uint32_t kSerializationVersion = 10u;
        static constexpr std::size_t kMaxRecordBytes = 4u * 1024u * 1024u;

        [[nodiscard]] static std::vector<std::uint8_t> EncodeCampaign(
            const PersistentState& a_state,
            std::uint32_t a_version = kSerializationVersion);
        [[nodiscard]] static bool DecodeCampaign(const std::vector<std::uint8_t>& a_bytes,
                                                 PersistentState& a_state,
                                                 std::uint32_t a_version = kSerializationVersion) noexcept;

        [[nodiscard]] static std::vector<std::uint8_t> EncodeRoster(const PersistentState& a_state);
        [[nodiscard]] static bool DecodeRoster(const std::vector<std::uint8_t>& a_bytes,
                                               PersistentState& a_state,
                                               std::uint32_t a_version = kSerializationVersion) noexcept;

        [[nodiscard]] static std::vector<std::uint8_t> EncodeMortality(const PersistentState& a_state);
        [[nodiscard]] static bool DecodeMortality(const std::vector<std::uint8_t>& a_bytes,
                                                  PersistentState& a_state) noexcept;

        [[nodiscard]] static std::vector<std::uint8_t> EncodeIntel(const PersistentState& a_state);
        [[nodiscard]] static bool DecodeIntel(const std::vector<std::uint8_t>& a_bytes,
                                              PersistentState& a_state) noexcept;
    };
} // namespace TrueBlood::Core
