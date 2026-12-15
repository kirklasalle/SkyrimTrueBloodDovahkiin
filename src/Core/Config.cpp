#include "Core/Config.hpp"
#include "Core/JsonLite.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace TrueBlood::Core
{
    namespace
    {
        [[nodiscard]] std::string Trim(std::string_view a_sv)
        {
            std::size_t start = 0;
            while (start < a_sv.size() && std::isspace(static_cast<unsigned char>(a_sv[start])))
            {
                ++start;
            }
            std::size_t end = a_sv.size();
            while (end > start && std::isspace(static_cast<unsigned char>(a_sv[end - 1])))
            {
                --end;
            }
            return std::string{a_sv.substr(start, end - start)};
        }

        [[nodiscard]] std::string ToLower(std::string_view a_sv)
        {
            std::string out{a_sv};
            std::transform(out.begin(), out.end(), out.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }

        [[nodiscard]] bool ParseBool(std::string_view a_val, bool a_fallback) noexcept
        {
            const auto lower = ToLower(Trim(a_val));
            if (lower == "true" || lower == "1" || lower == "yes" || lower == "on")
            {
                return true;
            }
            if (lower == "false" || lower == "0" || lower == "no" || lower == "off")
            {
                return false;
            }
            return a_fallback;
        }

        [[nodiscard]] double ParseDouble(std::string_view a_val, double a_fallback) noexcept
        {
            const auto trimmed = Trim(a_val);
            if (trimmed.empty())
            {
                return a_fallback;
            }
            char* endPtr = nullptr;
            const double parsed = std::strtod(trimmed.c_str(), &endPtr);
            if (endPtr == trimmed.c_str() || !std::isfinite(parsed))
            {
                return a_fallback;
            }
            return parsed;
        }

        [[nodiscard]] std::int64_t ParseInt(std::string_view a_val, std::int64_t a_fallback) noexcept
        {
            const auto trimmed = Trim(a_val);
            if (trimmed.empty())
            {
                return a_fallback;
            }
            char* endPtr = nullptr;
            const long long parsed = std::strtoll(trimmed.c_str(), &endPtr, 0);
            if (endPtr == trimmed.c_str())
            {
                return a_fallback;
            }
            return static_cast<std::int64_t>(parsed);
        }
    } // namespace

    void RuntimeConfig::ResetDefaults() noexcept
    {
        *this = RuntimeConfig{};
    }

    bool RuntimeConfig::LoadFromIni(const std::filesystem::path& a_path) noexcept
    {
        try
        {
            std::error_code ec;
            const auto sz = std::filesystem::file_size(a_path, ec);
            if (ec || sz > 1024u * 1024u)
            {
                return false;
            }
            std::ifstream file(a_path);
            if (!file.is_open())
            {
                return false;
            }

            std::string section;
            std::string line;
        while (std::getline(file, line))
        {
            const auto trimmed = Trim(line);
            if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#')
            {
                continue;
            }
            if (trimmed.front() == '[' && trimmed.back() == ']')
            {
                section = ToLower(trimmed.substr(1, trimmed.size() - 2));
                continue;
            }

            const auto eq = trimmed.find('=');
            if (eq == std::string::npos)
            {
                continue;
            }

            const auto key = ToLower(Trim(std::string_view{trimmed}.substr(0, eq)));
            const auto val = Trim(std::string_view{trimmed}.substr(eq + 1));

            if (section == "general")
            {
                if (key == "benabled")
                {
                    enabled = ParseBool(val, enabled);
                }
                else if (key == "spacingmode")
                {
                    pacingMode = (ToLower(val) == "strict") ? PacingMode::Strict
                                                            : PacingMode::Elastic;
                }
                else if (key == "smortalitymode")
                {
                    mortalityMode = (ToLower(val) == "lineage") ? MortalityMode::Lineage
                                                                : MortalityMode::Standard;
                }
                else if (key == "sdragonbornvulnerability")
                {
                    vulnerabilityMode = (ToLower(val) == "hardcorealduinescalation")
                                            ? VulnerabilityMode::HardcoreAlduinEscalation
                                            : VulnerabilityMode::HeroicRetreat;
                }
                else if (key == "ftickintervalseconds")
                {
                    tickIntervalSeconds = std::clamp(ParseDouble(val, tickIntervalSeconds), 0.25, 30.0);
                }
                else if (key == "iloglevel")
                {
                    logLevel = static_cast<int>(std::clamp<std::int64_t>(ParseInt(val, logLevel), 0, 4));
                }
                else if (key == "benabledungeonaftermath")
                {
                    enableDungeonAftermath = ParseBool(val, enableDungeonAftermath);
                }
                else if (key == "benablemidsaveadoption")
                {
                    enableMidSaveAdoption = ParseBool(val, enableMidSaveAdoption);
                }
                else if (key == "bpreserveexistingplayershoutsonmidsave")
                {
                    preserveExistingPlayerShoutsOnMidSave =
                        ParseBool(val, preserveExistingPlayerShoutsOnMidSave);
                }
            }
            else if (section == "console")
            {
                if (key == "benableconsolecommands")
                {
                    enableConsoleCommands = ParseBool(val, enableConsoleCommands);
                }
            }
            else if (section == "ui")
            {
                if (key == "iconfigpanelhotkey")
                {
                    configPanelHotkey = static_cast<std::uint32_t>(
                        std::clamp<std::int64_t>(ParseInt(val, configPanelHotkey), 0, 255));
                }
                else if (key == "iconfigpanelmodifier")
                {
                    configPanelModifier = static_cast<std::uint32_t>(
                        std::clamp<std::int64_t>(ParseInt(val, configPanelModifier), 0, 3));
                }
                else if (key == "isquadorderhotkey")
                {
                    squadOrderHotkey = static_cast<std::uint32_t>(
                        std::clamp<std::int64_t>(ParseInt(val, squadOrderHotkey), 0, 255));
                }
                else if (key == "isquadordermodifier")
                {
                    squadOrderModifier = static_cast<std::uint32_t>(
                        std::clamp<std::int64_t>(ParseInt(val, squadOrderModifier), 0, 3));
                }
                else if (key == "busemodalrumordialog" || key == "brumorusepopupbox")
                {
                    useModalRumorDialog = ParseBool(val, useModalRumorDialog);
                }
            }
            else if (section == "integrations")
            {
                if (key == "benabletruegazecooperation")
                {
                    enableTrueGazeCooperation = ParseBool(val, enableTrueGazeCooperation);
                }
            }
            else if (section == "agency")
            {
                if (key == "benabledailyroutines")
                {
                    enableDailyRoutines = ParseBool(val, enableDailyRoutines);
                }
                else if (key == "benablepremiersidequests")
                {
                    enablePremierSidequests = ParseBool(val, enablePremierSidequests);
                }
                else if (key == "bflyonthewallnarration")
                {
                    flyOnTheWallNarration = ParseBool(val, flyOnTheWallNarration);
                }
                else if (key == "benablewildernesscamping")
                {
                    enableWildernessCamping = ParseBool(val, enableWildernessCamping);
                }
                else if (key == "benablemilestoneautosaves")
                {
                    enableMilestoneAutosaves = ParseBool(val, enableMilestoneAutosaves);
                }
                else if (key == "benablelastknownmapmarker")
                {
                    enableLastKnownMapMarker = ParseBool(val, enableLastKnownMapMarker);
                }
                else if (key == "benablefollowerrewards")
                {
                    enableFollowerRewards = ParseBool(val, enableFollowerRewards);
                }
                else if (key == "sdragonbornguildpreference")
                {
                    dragonbornGuildPreference = val;
                }
                else if (key == "sdragonbornwarstance")
                {
                    dragonbornWarStance = val;
                }
            }
            else if (section == "progression")
            {
                if (key == "fwatchtowerwindowstartdays")
                {
                    watchtowerWindowStartDays =
                        std::clamp(ParseDouble(val, watchtowerWindowStartDays), 0.5, 30.0);
                }
                else if (key == "fwatchtowerwindowenddays")
                {
                    watchtowerWindowEndDays =
                        std::clamp(ParseDouble(val, watchtowerWindowEndDays),
                                   watchtowerWindowStartDays + 0.5, 60.0);
                }
                else if (key == "fpostwatchtowerspeedmultiplier")
                {
                    postWatchtowerSpeedMultiplier =
                        std::clamp(ParseDouble(val, postWatchtowerSpeedMultiplier), 0.5, 5.0);
                }
                else if (key == "iasymmetricleveloffset")
                {
                    asymmetricLevelOffset =
                        static_cast<std::int32_t>(std::clamp<std::int64_t>(ParseInt(val, asymmetricLevelOffset), 0, 30));
                }
            }
            else if (section == "roster")
            {
                if (key == "imaxfollowers")
                {
                    maxFollowers =
                        static_cast<std::uint8_t>(std::clamp<std::int64_t>(ParseInt(val, maxFollowers), 1, 4));
                }
                else if (key == "ifriendlyfiregracehits")
                {
                    friendlyFireGraceHits =
                        static_cast<std::uint32_t>(std::clamp<std::int64_t>(ParseInt(val, friendlyFireGraceHits), 1, 20));
                }
                else if (key == "benablecompanyantiblocking")
                {
                    enableCompanyAntiBlocking = ParseBool(val, enableCompanyAntiBlocking);
                }
            }
            else if (section == "mortality")
            {
                if (key == "fplayerbleedoutseconds")
                {
                    playerBleedoutSeconds =
                        std::clamp(ParseDouble(val, playerBleedoutSeconds), 3.0, 120.0);
                }
                else if (key == "fdragonbornrecoverydays")
                {
                    dragonbornRecoveryDays =
                        std::clamp(ParseDouble(val, dragonbornRecoveryDays), 1.0, 14.0);
                }
                else if (key == "flineageclockadvancedays")
                {
                    lineageClockAdvanceDays =
                        std::clamp(ParseDouble(val, lineageClockAdvanceDays), 0.5, 14.0);
                }
            }
            else if (section == "forms")
            {
                if (key == "spluginname")
                {
                    pluginName = val;
                }
                else if (key == "udragonbornactorbaselocalid")
                {
                    dragonbornActorBaseLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, dragonbornActorBaseLocalId));
                }
                else if (key == "ubroadsheetbooklocalid")
                {
                    broadsheetBookLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, broadsheetBookLocalId));
                }
                else if (key == "utrackersledgerbooklocalid")
                {
                    trackersLedgerBookLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, trackersLedgerBookLocalId));
                }
                else if (key == "ucompanyfactionlocalid")
                {
                    companyFactionLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, companyFactionLocalId));
                }
                else if (key == "usandboxpackagelocalid")
                {
                    sandboxPackageLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, sandboxPackageLocalId));
                }
                else if (key == "utravelpackagelocalid")
                {
                    travelPackageLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, travelPackageLocalId));
                }
                else if (key == "uholdpositionpackagelocalid")
                {
                    holdPositionPackageLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, holdPositionPackageLocalId));
                }
                else if (key == "ufollowpackagelocalid")
                {
                    followPackageLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, followPackageLocalId));
                }
                else if (key == "ucandidatevanguardlocalid")
                {
                    candidateVanguardLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, candidateVanguardLocalId));
                }
                else if (key == "ucandidaterangedlocalid")
                {
                    candidateRangedLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, candidateRangedLocalId));
                }
                else if (key == "ucandidatehealerlocalid")
                {
                    candidateHealerLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, candidateHealerLocalId));
                }
                else if (key == "ucandidatescoutlocalid")
                {
                    candidateScoutLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, candidateScoutLocalId));
                }
                else if (key == "urumorquestlocalid")
                {
                    rumorQuestLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, rumorQuestLocalId));
                }
                else if (key == "uinnrumorinfolocalid")
                {
                    innRumorInfoLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, innRumorInfoLocalId));
                }
                else if (key == "udbdialogquestlocalid")
                {
                    dbDialogQuestLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, dbDialogQuestLocalId));
                }
                else if (key == "udbhelloinfolocalid")
                {
                    dbHelloInfoLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, dbHelloInfoLocalId));
                }
                else if (key == "udbstatusinfolocalid")
                {
                    dbStatusInfoLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, dbStatusInfoLocalId));
                }
                else if (key == "udbintelinfo" || key == "udbintelinfolocalid")
                {
                    dbIntelInfoLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, dbIntelInfoLocalId));
                }
                else if (key == "udbjoininfolocalid")
                {
                    dbJoinInfoLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, dbJoinInfoLocalId));
                }
                else if (key == "udbpollinfolocalid")
                {
                    dbPollInfoLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, dbPollInfoLocalId));
                }
                else if (key == "udborderinfolocalid")
                {
                    dbOrderInfoLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, dbOrderInfoLocalId));
                }
                else if (key == "udbroutineinfolocalid")
                {
                    dbRoutineInfoLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, dbRoutineInfoLocalId));
                }
                else if (key == "udbfactioninfolocalid")
                {
                    dbFactionInfoLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, dbFactionInfoLocalId));
                }
                else if (key == "utraumaspelllocalid")
                {
                    traumaSpellLocalId =
                        static_cast<std::uint32_t>(ParseInt(val, traumaSpellLocalId));
                }
            }
        }
            watchtowerWindowEndDays =
                std::clamp(watchtowerWindowEndDays, watchtowerWindowStartDays + 0.5, 60.0);
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    bool RuntimeConfig::SaveToIni(const std::filesystem::path& a_path) const noexcept
    {
        try
        {
            std::error_code ec;
            if (a_path.has_parent_path())
            {
                std::filesystem::create_directories(a_path.parent_path(), ec);
            }

            std::ofstream file(a_path, std::ios::trunc);
            if (!file.is_open())
            {
                return false;
            }

        file << "[General]\n"
             << "bEnabled=" << (enabled ? "true" : "false") << "\n"
             << "sPacingMode=" << ToString(pacingMode) << "\n"
             << "sMortalityMode=" << ToString(mortalityMode) << "\n"
             << "sDragonbornVulnerability=" << ToString(vulnerabilityMode) << "\n"
             << "fTickIntervalSeconds=" << tickIntervalSeconds << "\n"
             << "iLogLevel=" << logLevel << "\n"
             << "bEnableDungeonAftermath=" << (enableDungeonAftermath ? "true" : "false") << "\n"
             << "bEnableMidSaveAdoption=" << (enableMidSaveAdoption ? "true" : "false") << "\n"
             << "bPreserveExistingPlayerShoutsOnMidSave="
             << (preserveExistingPlayerShoutsOnMidSave ? "true" : "false") << "\n\n"
             << "[Console]\n"
             << "bEnableConsoleCommands=" << (enableConsoleCommands ? "true" : "false") << "\n\n"
             << "[UI]\n"
             << "iConfigPanelHotkey=" << configPanelHotkey << "\n"
             << "iConfigPanelModifier=" << configPanelModifier << "\n"
             << "iSquadOrderHotkey=" << squadOrderHotkey << "\n"
             << "iSquadOrderModifier=" << squadOrderModifier << "\n"
             << "bUseModalRumorDialog=" << (useModalRumorDialog ? "true" : "false") << "\n\n"
             << "[Integrations]\n"
             << "bEnableTrueGazeCooperation=" << (enableTrueGazeCooperation ? "true" : "false") << "\n\n"
             << "[Agency]\n"
             << "bEnableDailyRoutines=" << (enableDailyRoutines ? "true" : "false") << "\n"
             << "bEnablePremierSidequests=" << (enablePremierSidequests ? "true" : "false") << "\n"
             << "bFlyOnTheWallNarration=" << (flyOnTheWallNarration ? "true" : "false") << "\n"
             << "bEnableWildernessCamping=" << (enableWildernessCamping ? "true" : "false") << "\n"
             << "bEnableMilestoneAutosaves=" << (enableMilestoneAutosaves ? "true" : "false") << "\n"
             << "bEnableLastKnownMapMarker=" << (enableLastKnownMapMarker ? "true" : "false") << "\n"
             << "bEnableFollowerRewards=" << (enableFollowerRewards ? "true" : "false") << "\n"
             << "sDragonbornGuildPreference=" << dragonbornGuildPreference << "\n"
             << "sDragonbornWarStance=" << dragonbornWarStance << "\n\n"
             << "[Progression]\n"
             << "fWatchtowerWindowStartDays=" << watchtowerWindowStartDays << "\n"
             << "fWatchtowerWindowEndDays=" << watchtowerWindowEndDays << "\n"
             << "fPostWatchtowerSpeedMultiplier=" << postWatchtowerSpeedMultiplier << "\n"
             << "iAsymmetricLevelOffset=" << asymmetricLevelOffset << "\n\n"
             << "[Roster]\n"
             << "iMaxFollowers=" << static_cast<unsigned>(maxFollowers) << "\n"
             << "iFriendlyFireGraceHits=" << friendlyFireGraceHits << "\n"
             << "bEnableCompanyAntiBlocking=" << (enableCompanyAntiBlocking ? "true" : "false") << "\n\n"
             << "[Mortality]\n"
             << "fPlayerBleedoutSeconds=" << playerBleedoutSeconds << "\n"
             << "fDragonbornRecoveryDays=" << dragonbornRecoveryDays << "\n"
             << "fLineageClockAdvanceDays=" << lineageClockAdvanceDays << "\n\n"
             << "[Forms]\n"
             << "sPluginName=" << pluginName << "\n"
             << "uDragonbornActorBaseLocalId=0x" << std::hex << dragonbornActorBaseLocalId << std::dec << "\n"
             << "uBroadsheetBookLocalId=0x" << std::hex << broadsheetBookLocalId << std::dec << "\n"
             << "uTrackersLedgerBookLocalId=0x" << std::hex << trackersLedgerBookLocalId << std::dec << "\n"
             << "uCompanyFactionLocalId=0x" << std::hex << companyFactionLocalId << std::dec << "\n"
             << "uSandboxPackageLocalId=0x" << std::hex << sandboxPackageLocalId << std::dec << "\n"
             << "uTravelPackageLocalId=0x" << std::hex << travelPackageLocalId << std::dec << "\n"
             << "uHoldPositionPackageLocalId=0x" << std::hex << holdPositionPackageLocalId << std::dec << "\n"
             << "uFollowPackageLocalId=0x" << std::hex << followPackageLocalId << std::dec << "\n"
             << "uCandidateVanguardLocalId=0x" << std::hex << candidateVanguardLocalId << std::dec << "\n"
             << "uCandidateRangedLocalId=0x" << std::hex << candidateRangedLocalId << std::dec << "\n"
             << "uCandidateHealerLocalId=0x" << std::hex << candidateHealerLocalId << std::dec << "\n"
             << "uCandidateScoutLocalId=0x" << std::hex << candidateScoutLocalId << std::dec << "\n"
             << "uRumorQuestLocalId=0x" << std::hex << rumorQuestLocalId << std::dec << "\n"
             << "uInnRumorInfoLocalId=0x" << std::hex << innRumorInfoLocalId << std::dec << "\n"
             << "uDbDialogQuestLocalId=0x" << std::hex << dbDialogQuestLocalId << std::dec << "\n"
             << "uDbHelloInfoLocalId=0x" << std::hex << dbHelloInfoLocalId << std::dec << "\n"
             << "uDbStatusInfoLocalId=0x" << std::hex << dbStatusInfoLocalId << std::dec << "\n"
             << "uDbIntelInfoLocalId=0x" << std::hex << dbIntelInfoLocalId << std::dec << "\n"
             << "uDbJoinInfoLocalId=0x" << std::hex << dbJoinInfoLocalId << std::dec << "\n"
             << "uDbPollInfoLocalId=0x" << std::hex << dbPollInfoLocalId << std::dec << "\n"
             << "uDbOrderInfoLocalId=0x" << std::hex << dbOrderInfoLocalId << std::dec << "\n"
             << "uDbRoutineInfoLocalId=0x" << std::hex << dbRoutineInfoLocalId << std::dec << "\n"
             << "uDbFactionInfoLocalId=0x" << std::hex << dbFactionInfoLocalId << std::dec << "\n"
             << "uTraumaSpellLocalId=0x" << std::hex << traumaSpellLocalId << std::dec << "\n";

            return file.good();
        }
        catch (...)
        {
            return false;
        }
    }

    bool RuntimeConfig::LoadProfileJson(const std::filesystem::path& a_path) noexcept
    {
        try
        {
            JsonValue root;
            if (!LoadJsonFile(a_path, root) || !root.IsObject())
            {
                return false;
            }

        if (const auto* identity = root.Find("identity"); identity && identity->IsObject())
        {
            if (const auto* nm = identity->Find("name"); nm && nm->IsString())
            {
                const auto s = nm->AsString();
                if (!s.empty())
                {
                    dragonbornName = s;
                }
            }
            if (const auto* lvl = identity->Find("initialLevel"); lvl && lvl->IsNumber())
            {
                dragonbornInitialLevel =
                    static_cast<std::uint16_t>(std::clamp<std::int64_t>(lvl->AsInt(dragonbornInitialLevel), 1, 80));
            }
            if (const auto* temp = identity->Find("temperament"); temp && temp->IsObject())
            {
                if (const auto* v = temp->Find("pragmatism"); v && v->IsNumber() && std::isfinite(v->AsDouble()))
                {
                    temperamentPragmatism = std::clamp(v->AsDouble(), 0.0, 1.0);
                }
                if (const auto* v = temp->Find("honorBaseline"); v && v->IsNumber() && std::isfinite(v->AsDouble()))
                {
                    temperamentHonor = std::clamp(v->AsDouble(), 0.0, 1.0);
                }
                if (const auto* v = temp->Find("ruthlessnessBaseline"); v && v->IsNumber() && std::isfinite(v->AsDouble()))
                {
                    temperamentRuthlessness = std::clamp(v->AsDouble(), 0.0, 1.0);
                }
                if (const auto* v = temp->Find("suspicionOfGlorySeekers"); v && v->IsNumber() && std::isfinite(v->AsDouble()))
                {
                    suspicionOfGlorySeekers = std::clamp(v->AsDouble(), 0.0, 1.0);
                }
            }
        }

        if (const auto* scaling = root.Find("scaling"); scaling && scaling->IsObject())
        {
            if (const auto* off = scaling->Find("asymmetricOffset"); off && off->IsNumber())
            {
                asymmetricLevelOffset =
                    static_cast<std::int32_t>(std::clamp<std::int64_t>(off->AsInt(asymmetricLevelOffset), 0, 30));
            }
            if (const auto* floors = scaling->Find("actLevelFloors"); floors && floors->IsObject())
            {
                if (const auto* v = floors->Find("Act1_Awakening"); v && v->IsNumber())
                {
                    actLevelFloors[0] = static_cast<std::uint16_t>(std::clamp<std::int64_t>(v->AsInt(11), 1, 80));
                }
                if (const auto* v = floors->Find("Act2_Ascent"); v && v->IsNumber())
                {
                    actLevelFloors[1] = static_cast<std::uint16_t>(std::clamp<std::int64_t>(v->AsInt(20), 1, 80));
                }
                if (const auto* v = floors->Find("Act3_Climax"); v && v->IsNumber())
                {
                    actLevelFloors[2] = static_cast<std::uint16_t>(std::clamp<std::int64_t>(v->AsInt(32), 1, 80));
                }
            }
            if (const auto* ceilings = scaling->Find("actLevelCeilings"); ceilings && ceilings->IsObject())
            {
                if (const auto* v = ceilings->Find("Act1_Awakening"); v && v->IsNumber())
                {
                    actLevelCeilings[0] = static_cast<std::uint16_t>(
                        std::clamp<std::int64_t>(v->AsInt(24), actLevelFloors[0], 100));
                }
                if (const auto* v = ceilings->Find("Act2_Ascent"); v && v->IsNumber())
                {
                    actLevelCeilings[1] = static_cast<std::uint16_t>(
                        std::clamp<std::int64_t>(v->AsInt(42), actLevelFloors[1], 100));
                }
                if (const auto* v = ceilings->Find("Act3_Climax"); v && v->IsNumber())
                {
                    actLevelCeilings[2] = static_cast<std::uint16_t>(
                        std::clamp<std::int64_t>(v->AsInt(60), actLevelFloors[2], 100));
                }
            }
        }

        if (const auto* rec = root.Find("organicRecruitment"); rec && rec->IsObject())
        {
            if (const auto* cap = rec->Find("phase2MaxSlots"); cap && cap->IsNumber())
            {
                maxFollowers = static_cast<std::uint8_t>(std::clamp<std::int64_t>(cap->AsInt(maxFollowers), 1, 4));
            }
            if (const auto* thresh = rec->Find("telemetryThresholds"); thresh && thresh->IsObject())
            {
                if (const auto* v = thresh->Find("aerialDamageForRangedNeed"); v && v->IsNumber() && std::isfinite(v->AsDouble()))
                {
                    aerialDamageThreshold = std::clamp(v->AsDouble(), 10.0, 5000.0);
                }
                if (const auto* v = thresh->Find("flankStaggersForVanguardNeed"); v && v->IsNumber())
                {
                    flankStaggerThreshold = static_cast<std::uint32_t>(std::clamp<std::int64_t>(v->AsInt(5), 1, 100));
                }
                if (const auto* v = thresh->Find("potionsBurnedForHealerNeed"); v && v->IsNumber())
                {
                    potionsBurnedThreshold = static_cast<std::uint32_t>(std::clamp<std::int64_t>(v->AsInt(4), 1, 100));
                }
                if (const auto* v = thresh->Find("ambushesForScoutNeed"); v && v->IsNumber())
                {
                    ambushThreshold = static_cast<std::uint32_t>(std::clamp<std::int64_t>(v->AsInt(2), 1, 100));
                }
            }
            if (const auto* mins = rec->Find("minimumWorthinessScore"); mins && mins->IsObject())
            {
                const char* keys[4] = {"slot1", "slot2", "slot3", "slot4"};
                for (int i = 0; i < 4; ++i)
                {
                    if (const auto* v = mins->Find(keys[i]); v && v->IsNumber() && std::isfinite(v->AsDouble()))
                    {
                        slotWorthinessMinimums[i] = std::clamp(v->AsDouble(), 0.0, 200.0);
                    }
                }
            }
        }

            for (std::size_t i = 0; i < 3; ++i)
            {
                actLevelCeilings[i] = std::max(actLevelCeilings[i], actLevelFloors[i]);
            }
            return true;
        }
        catch (...)
        {
            return false;
        }
    }
} // namespace TrueBlood::Core
