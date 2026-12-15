#!/usr/bin/env python3
"""
True Blood Dovahkiin — Thin ESL-Flagged Static Data Stub Builder (v1.3.0)

Generates:
  - `skyrim/Data/TrueBloodDovahkiin.esl` (0x00000201 ESL-flagged light master, Skyrim.esm ONLY)
  - `skyrim/Data/SEQ/TrueBloodDovahkiin.seq` (start-enabled quest SEQ registration)
  - Clean-room 44.1 kHz 16-bit mono PCM timing `.wav` files for innkeeper voice types
    (zero Bethesda BSA assets; guarantees readable subtitles without Fuz Ro D-oh).

Canonical top-level GRUP order: FACT -> MGEF -> SPEL -> BOOK -> NPC_ -> DIAL -> QUST -> PACK -> DLBR
Zero vanilla record edits; zero Papyrus scripts (zero VMAD subrecords).

Run: python scripts/Build-TrueBloodEsl.py [--verify-only]
"""

from pathlib import Path
import struct
import sys
import wave


TES4_LIGHT_MASTER_FLAGS = 0x00000201  # kMaster (0x01) | kLight (0x200), inline ZStrings (no 0x80)
SSE_FORM_VERSION = 44

# Local ESL-compact FormIDs (master index 0x01 -> 0x010008xx)
FORM_NPC_DRAGONBORN = 0x01000800
FORM_BOOK_DISPATCH = 0x01000801
FORM_BOOK_LEDGER = 0x01000802
FORM_FACT_COMPANY = 0x01000803
FORM_PACK_SANDBOX_CURRENT = 0x01000804
FORM_PACK_TRAVEL_LINKED = 0x01000805
FORM_PACK_HOLD_LINKED = 0x01000806
FORM_PACK_FOLLOW_LEADER = 0x01000807

FORM_NPC_CAND_VANGUARD = 0x01000810
FORM_NPC_CAND_RANGED = 0x01000811
FORM_NPC_CAND_HEALER = 0x01000812
FORM_NPC_CAND_SCOUT = 0x01000813

FORM_QUST_RUMORS = 0x01000820
FORM_DLBR_INN_RUMOR = 0x01000821
FORM_DIAL_INN_RUMOR = 0x01000822
FORM_INFO_INN_RUMOR = 0x01000823

FORM_QUST_DB_DIALOG = 0x01000824
FORM_DIAL_DB_HELLO = 0x01000826
FORM_INFO_DB_HELLO = 0x01000827
FORM_DIAL_DB_STATUS = 0x01000828
FORM_INFO_DB_STATUS = 0x01000829
FORM_DIAL_DB_INTEL = 0x0100082A
FORM_INFO_DB_INTEL = 0x0100082B
FORM_DIAL_DB_JOIN = 0x0100082C
FORM_INFO_DB_JOIN = 0x0100082D
FORM_DIAL_DB_POLL = 0x0100082E
FORM_INFO_DB_POLL = 0x0100082F

FORM_MGEF_TRAUMA_HP = 0x01000830
FORM_MGEF_TRAUMA_ST = 0x01000831
FORM_SPEL_TRAUMA = 0x01000832

FORM_DIAL_DB_ORDER = 0x01000834
FORM_INFO_DB_ORDER = 0x01000835
FORM_DLBR_DB_STATUS = 0x01000836
FORM_DLBR_DB_INTEL = 0x01000837
FORM_DLBR_DB_JOIN = 0x01000838
FORM_DLBR_DB_POLL = 0x01000839
FORM_DLBR_DB_ORDER = 0x0100083A

FORM_DIAL_DB_ROUTINE = 0x0100083B
FORM_INFO_DB_ROUTINE = 0x0100083C
FORM_DLBR_DB_ROUTINE = 0x0100083D
FORM_DIAL_DB_FACTION = 0x0100083E
FORM_INFO_DB_FACTION = 0x0100083F
FORM_DLBR_DB_FACTION = 0x01000840

NEXT_OBJECT_ID = 0x00000860

# Verified Skyrim.esm FormIDs (0x00xxxxxx)
VANILLA_TPLT_STENVAR = 0x000B9983
VANILLA_TPLT_VORSTAG = 0x000B997F
VANILLA_TPLT_JENASSA = 0x000B9982
VANILLA_TPLT_MARCURIO = 0x000B9980
VANILLA_TPLT_LYDIA = 0x000A2C8E

VANILLA_RACE_NORD = 0x00013746
VANILLA_RACE_DARK_ELF = 0x00013742
VANILLA_RACE_IMPERIAL = 0x00013744
VANILLA_VTYP_MALE_BRUTE = 0x00013ADA

VANILLA_CLASS_WARRIOR = 0x00013176
VANILLA_CLASS_COMBAT_RANGER = 0x0001CE15
VANILLA_CLASS_MYSTIC = 0x0001E7D0

VANILLA_CSTY_BOSS_2H = 0x0003DECF
VANILLA_CSTY_MELEE_LVL1 = 0x0003BE1B
VANILLA_CSTY_MISSILE = 0x0003BE1D
VANILLA_CSTY_MAGIC = 0x0003BE1C

VANILLA_OTFT_STUDDED = 0x00037C52
VANILLA_WEAP_STEEL_GREATSWORD = 0x00013987
VANILLA_WEAP_STEEL_BATTLEAXE = 0x00013984
VANILLA_WEAP_HUNTING_BOW = 0x00013985

VANILLA_KW_VENDOR_BOOK = 0x000937A2
VANILLA_STAT_HIGH_POLY_NOTE = 0x00097788
VANILLA_STAT_RARE_BOOK = 0x0008ADAF
VANILLA_SND_NOTE_UP = 0x000C7A54
VANILLA_FACT_JOB_INNKEEPER = 0x0005091B


def subrec(tag: bytes, payload: bytes) -> bytes:
    assert len(tag) == 4
    if len(payload) <= 0xFFFF:
        return tag + struct.pack("<H", len(payload)) + payload
    return b"XXXX" + struct.pack("<HI", 4, len(payload)) + tag + struct.pack("<H", 0) + payload


def zstr(text: str) -> bytes:
    return text.encode("windows-1252") + b"\x00"


def u32(val: int) -> bytes:
    return struct.pack("<I", val)


def record(rtype: bytes, form_id: int, subrecords: list[bytes], flags: int = 0) -> bytes:
    assert len(rtype) == 4
    body = b"".join(subrecords)
    header = struct.pack("<4sIIIHHHH", rtype, len(body), flags, form_id, 0, 0, SSE_FORM_VERSION, 0)
    return header + body


def grup(label: bytes, records: list[bytes]) -> bytes:
    assert len(label) == 4
    body = b"".join(records)
    total_size = 24 + len(body)
    header = struct.pack("<4sI4sIHH", b"GRUP", total_size, label, 0, 0, 0) + b"\x00\x00\x00\x00"
    return header + body


def build_company_faction() -> bytes:
    crva = bytes(20)
    venv = bytes(12)
    subs = [
        subrec(b"EDID", zstr("TBD_CompanyFaction")),
        subrec(b"FULL", zstr("Shield-Company of the Dragonborn")),
        subrec(b"DATA", u32(0)),
        subrec(b"CRVA", crva),
        subrec(b"VENV", venv),
    ]
    return record(b"FACT", FORM_FACT_COMPANY, subs)


def build_dispatch_book() -> bytes:
    fallback_text = (
        "<p align=\"left\">\r\n"
        "THE DOVAHKIIN DISPATCH\r\n\r\n"
        "A courier broadsheet tracking sightings of the True Dragonborn across Skyrim's holds.\r\n\r\n"
        "Open this dispatch with TrueBloodDovahkiin.dll active to read live Dungeon Master updates, "
        "current hold sightings, open companion slots, and priority tactical roles.\r\n"
        "</p>"
    )
    assert all(ord(ch) < 128 for ch in fallback_text)
    data = struct.pack("<BBHIIf", 0, 0, 0, 0xFFFFFFFF, 0, 0.0)
    subs = [
        subrec(b"EDID", zstr("TBD_Book_DovahkiinDispatch")),
        subrec(b"OBND", bytes(12)),
        subrec(b"FULL", zstr("The Dovahkiin Dispatch")),
        subrec(b"MODL", zstr("Clutter\\Books\\Note01.nif")),
        subrec(b"DESC", zstr(fallback_text)),
        subrec(b"YNAM", u32(VANILLA_SND_NOTE_UP)),
        subrec(b"KSIZ", u32(1)),
        subrec(b"KWDA", u32(VANILLA_KW_VENDOR_BOOK)),
        subrec(b"DATA", data),
        subrec(b"INAM", u32(VANILLA_STAT_HIGH_POLY_NOTE)),
        subrec(b"CNAM", zstr("A subscribed Skyrim courier news broadsheet.")),
    ]
    return record(b"BOOK", FORM_BOOK_DISPATCH, subs)


def build_ledger_book() -> bytes:
    fallback_text = (
        "<p align=\"left\">\r\n"
        "THE TRACKER'S LEDGER\r\n\r\n"
        "Your personal field log of tavern rumors, charted Word Walls, unclaimed dragon "
        "carcasses, and fallen comrades.\r\n\r\n"
        "Open this ledger with TrueBloodDovahkiin.dll active to inspect your live campaign trail.\r\n"
        "</p>"
    )
    assert all(ord(ch) < 128 for ch in fallback_text)
    obnd = bytes.fromhex("f5fff1fffdff0b000f000300")
    data = struct.pack("<BBHIIf", 0, 0, 0, 0xFFFFFFFF, 0, 0.5)
    subs = [
        subrec(b"EDID", zstr("TBD_Book_TrackersLedger")),
        subrec(b"OBND", obnd),
        subrec(b"FULL", zstr("The Tracker's Ledger")),
        subrec(b"MODL", zstr("Clutter\\Books\\Book02LowPoly02.nif")),
        subrec(b"DESC", zstr(fallback_text)),
        subrec(b"KSIZ", u32(1)),
        subrec(b"KWDA", u32(VANILLA_KW_VENDOR_BOOK)),
        subrec(b"DATA", data),
        subrec(b"INAM", u32(VANILLA_STAT_RARE_BOOK)),
        subrec(b"CNAM", zstr("A leather-bound field journal for tracking the Dragonborn.")),
    ]
    return record(b"BOOK", FORM_BOOK_LEDGER, subs)


def build_npc(
    form_id: int,
    edid: str,
    full_name: str,
    short_name: str,
    flags: int,
    level: int,
    health_offset: int,
    stamina_offset: int,
    tplt_id: int,
    race_id: int,
    class_id: int,
    csty_id: int,
    outfit_id: int,
    weapon_id: int | None,
    confidence: int,
    assistance: int,
    factions: list[tuple[int, int]],
    voice_type_id: int | None = None,
) -> bytes:
    acbs = struct.pack(
        "<IhhHHHHHHhh",
        flags,
        0,
        stamina_offset,
        level,
        0,
        0,
        100,
        35,
        0x0001,
        health_offset,
        0,
    )
    assert len(acbs) == 24

    aidt = struct.pack("<BBBBBBBBIII", 1, confidence, 50, 3, 0, assistance, 0, 0, 0, 0, 0)
    assert len(aidt) == 20

    dnam = bytes.fromhex(
        "140f0f0f0f0f0f0f0f140f0f0f0f0f0f0f0f"
        "000000000000000000000000000000000000"
        "5c00b7004600100000000000017e5400"
    )
    assert len(dnam) == 52

    subs = [
        subrec(b"EDID", zstr(edid)),
        subrec(b"OBND", bytes(12)),
        subrec(b"ACBS", acbs),
    ]
    for fac_id, rank in factions:
        subs.append(subrec(b"SNAM", struct.pack("<IB3x", fac_id, rank & 0xFF)))
    if voice_type_id is not None:
        subs.append(subrec(b"VTCK", u32(voice_type_id)))
    subs.extend(
        [
            subrec(b"TPLT", u32(tplt_id)),
            subrec(b"RNAM", u32(race_id)),
        ]
    )
    if weapon_id is not None:
        subs.append(subrec(b"COCT", u32(1)))
        subs.append(subrec(b"CNTO", struct.pack("<II", weapon_id, 1)))
    subs.extend(
        [
            subrec(b"AIDT", aidt),
            subrec(b"PKID", u32(FORM_PACK_SANDBOX_CURRENT)),
            subrec(b"CNAM", u32(class_id)),
            subrec(b"FULL", zstr(full_name)),
            subrec(b"SHRT", zstr(short_name)),
            subrec(b"DATA", b""),
            subrec(b"DNAM", dnam),
            subrec(b"ZNAM", u32(csty_id)),
            subrec(b"NAM5", struct.pack("<H", 0x00FF)),
            subrec(b"NAM6", struct.pack("<f", 1.0)),
            subrec(b"NAM7", struct.pack("<f", 50.0)),
            subrec(b"NAM8", u32(1)),
            subrec(b"DOFT", u32(outfit_id)),
            subrec(b"QNAM", bytes(12)),
        ]
    )
    return record(b"NPC_", form_id, subs)


def build_quest_stub(form_id: int, edid: str) -> bytes:
    # Starts-enabled silent background quest hosting dialogue (zero Journal entries!)
    # DNAM: flags(u16)=0x0111 (kEnabled | kStartsEnabled | kRunOnce), priority(u8)=50, pad=0, delay=0, type=0 (None)
    dnam = struct.pack("<HBBII", 0x0111, 50, 0, 0, 0)
    subs = [
        subrec(b"EDID", zstr(edid)),
        subrec(b"DNAM", dnam),
        subrec(b"NEXT", b""),
        subrec(b"INDX", struct.pack("<HBB", 0, 0, 0)),
        subrec(b"QSDT", b"\x00"),
        subrec(b"ANAM", u32(0)),
    ]
    return record(b"QUST", form_id, subs)


def build_branch(form_id: int, edid: str, quest_id: int, dial_id: int) -> bytes:
    return record(
        b"DLBR",
        form_id,
        [
            subrec(b"EDID", zstr(edid)),
            subrec(b"QNAM", u32(quest_id)),
            subrec(b"TNAM", u32(0)),
            subrec(b"DNAM", u32(1)),
            subrec(b"SNAM", u32(dial_id)),
        ],
    )


def build_db_dialog_topics() -> list[bytes]:
    # CTDA: GetIsID(FORM_NPC_DRAGONBORN = 0x01000800) == 1.0f (func=72=0x0048, op=0x00 Equal)
    ctda_dragonborn = struct.pack(
        "<B3xfHHIIIII", 0x00, 1.0, 0x0048, 0, FORM_NPC_DRAGONBORN, 0, 0, 0, 0xFFFFFFFF
    )
    assert len(ctda_dragonborn) == 32

    enam_direct = struct.pack("<HH", 0x0200, 0)
    trdt_neutral = bytes.fromhex("000000003200000000000000010000000000000001000000")

    def make_topic(
        dial_id: int,
        info_id: int,
        branch_id: int | None,
        edid: str,
        prompt: str,
        line: str,
        is_hello: bool = False,
    ) -> bytes:
        assert all(ord(ch) < 128 for ch in prompt)
        assert all(ord(ch) < 128 for ch in line) and len(line) <= 148
        dial_subs = [
            subrec(b"EDID", zstr(edid)),
        ]
        if not is_hello:
            dial_subs.append(subrec(b"FULL", zstr(prompt)))
        dial_subs.append(subrec(b"PNAM", struct.pack("<f", 55.0 if not is_hello else 50.0)))
        if branch_id is not None:
            dial_subs.append(subrec(b"BNAM", u32(branch_id)))
        dial_subs.extend(
            [
                subrec(b"QNAM", u32(FORM_QUST_DB_DIALOG)),
                subrec(
                    b"DATA",
                    struct.pack("<BBH", 0, 7, 79) if is_hello else bytes.fromhex("00000000"),
                ),
                subrec(b"SNAM", b"HELO" if is_hello else b"CUST"),
                subrec(b"TIFC", u32(1)),
            ]
        )
        dial_rec = record(b"DIAL", dial_id, dial_subs)

        info_subs = [
            subrec(b"ENAM", enam_direct),
            subrec(b"PNAM", u32(0)),
            subrec(b"CNAM", b"\x00"),
            subrec(b"TRDT", trdt_neutral),
            subrec(b"NAM1", zstr(line)),
            subrec(b"NAM2", b"\x00"),
            subrec(b"NAM3", b"\x00"),
            subrec(b"CTDA", ctda_dragonborn),
        ]
        if not is_hello:
            info_subs.append(subrec(b"RNAM", zstr(prompt)))
        info_rec = record(b"INFO", info_id, info_subs)
        child_grup = (
            struct.pack("<4sIIIHH", b"GRUP", 24 + len(info_rec), dial_id, 7, 0, 0)
            + b"\x00\x00\x00\x00"
            + info_rec
        )
        return dial_rec + child_grup

    return [
        make_topic(
            FORM_DIAL_DB_HELLO,
            FORM_INFO_DB_HELLO,
            None,
            "TBD_DBHello",
            "",
            "Keep your steel sharp, traveler. Alduin's shadow grows longer every day.",
            is_hello=True,
        ),
        make_topic(
            FORM_DIAL_DB_STATUS,
            FORM_INFO_DB_STATUS,
            FORM_DLBR_DB_STATUS,
            "TBD_DBStatus",
            "How fares your hunt against the dragons?",
            "I press onward across the holds. Check your Dovahkiin Dispatch -- every step is marked.",
        ),
        make_topic(
            FORM_DIAL_DB_INTEL,
            FORM_INFO_DB_INTEL,
            FORM_DLBR_DB_INTEL,
            "TBD_DBIntel",
            "I have field intelligence to report.",
            "Good eye, friend. I have logged those ruins and fallen dragons into our campaign.",
        ),
        make_topic(
            FORM_DIAL_DB_JOIN,
            FORM_INFO_DB_JOIN,
            FORM_DLBR_DB_JOIN,
            "TBD_DBJoin",
            "I want a place in your Shield-Company.",
            "Only proven blades march at my flank. Declare your role and let deeds settle it.",
        ),
        make_topic(
            FORM_DIAL_DB_POLL,
            FORM_INFO_DB_POLL,
            FORM_DLBR_DB_POLL,
            "TBD_DBPoll",
            "Should the company vote on a sidequest detour?",
            "Let the shield-company weigh the road ahead. Speak the contract and we will poll it.",
        ),
        make_topic(
            FORM_DIAL_DB_ORDER,
            FORM_INFO_DB_ORDER,
            FORM_DLBR_DB_ORDER,
            "TBD_DBOrder",
            "About our formation, strategy, and supplies...",
            "State your counsel cleanly. We march, hold, or resupply as one company.",
        ),
        make_topic(
            FORM_DIAL_DB_ROUTINE,
            FORM_INFO_DB_ROUTINE,
            FORM_DLBR_DB_ROUTINE,
            "TBD_DBRoutine",
            "What are your plans and habits for today?",
            "A warrior eats, brews, hunts, and rests well before facing dragons. Tell me what you advise.",
        ),
        make_topic(
            FORM_DIAL_DB_FACTION,
            FORM_INFO_DB_FACTION,
            FORM_DLBR_DB_FACTION,
            "TBD_DBFaction",
            "Where do you stand on Skyrim's factions and the war?",
            "Guild steel, jarls' councils, and the coming war all touch Alduin's return. Hear where I stand.",
        ),
    ]


def build_rumor_dial_and_info() -> bytes:
    prompt = "Any word on the Nord Dragonborn?"
    line = (
        "Aye, caravan folk spoke of them not long ago. "
        "Check your Tracker's Ledger -- I marked the last hold they passed through."
    )
    assert all(ord(ch) < 128 for ch in prompt)
    assert all(ord(ch) < 128 for ch in line) and len(line) <= 148

    dial_subs = [
        subrec(b"EDID", zstr("TBD_AskDB")),
        subrec(b"FULL", zstr(prompt)),
        subrec(b"PNAM", struct.pack("<f", 50.0)),
        subrec(b"BNAM", u32(FORM_DLBR_INN_RUMOR)),
        subrec(b"QNAM", u32(FORM_QUST_RUMORS)),
        subrec(b"DATA", bytes.fromhex("00000000")),  # Category=Topic, Subtype=Custom
        subrec(b"SNAM", b"CUST"),
        subrec(b"TIFC", u32(1)),
    ]
    dial_rec = record(b"DIAL", FORM_DIAL_INN_RUMOR, dial_subs)

    # CTDA: GetInFaction(JobInnkeeperFaction 0x0005091B) == 1.0f (func=71=0x0047, op=0x00 Equal)
    ctda_innkeeper = struct.pack(
        "<B3xfHHIIIII", 0x00, 1.0, 0x0047, 0, VANILLA_FACT_JOB_INNKEEPER, 0, 0, 0, 0xFFFFFFFF
    )
    assert len(ctda_innkeeper) == 32

    enam_direct = struct.pack("<HH", 0x0200, 0)
    trdt_neutral = bytes.fromhex("000000003200000000000000010000000000000001000000")
    info_subs = [
        subrec(b"ENAM", enam_direct),
        subrec(b"PNAM", u32(0)),
        subrec(b"CNAM", b"\x00"),
        subrec(b"TRDT", trdt_neutral),
        subrec(b"NAM1", zstr(line)),
        subrec(b"NAM2", b"\x00"),
        subrec(b"NAM3", b"\x00"),
        subrec(b"CTDA", ctda_innkeeper),
        subrec(b"RNAM", zstr(prompt)),
    ]
    info_rec = record(b"INFO", FORM_INFO_INN_RUMOR, info_subs)
    child_grup = (
        struct.pack("<4sIIIHH", b"GRUP", 24 + len(info_rec), FORM_DIAL_INN_RUMOR, 7, 0, 0)
        + b"\x00\x00\x00\x00"
        + info_rec
    )
    return dial_rec + child_grup


def build_packages() -> list[bytes]:
    p1 = record(
        b"PACK",
        FORM_PACK_SANDBOX_CURRENT,
        [
            subrec(b"EDID", zstr("TBD_Pack_SandboxCurrent1024")),
            subrec(b"PKDT", bytes.fromhex("0000000012000200fffe0000")),
            subrec(b"PSDT", bytes.fromhex("ffff00ffff00000000000000")),
            subrec(b"PKCU", bytes.fromhex("0c00000054c201000a000000")),
            subrec(b"ANAM", zstr("Location")),
            subrec(b"PLDT", bytes.fromhex("0c0000000000000000040000")),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x01"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x01"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x01"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x01"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x01"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x01"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x00"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x00"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x00"),
            subrec(b"ANAM", zstr("Float")),
            subrec(b"CNAM", bytes.fromhex("00004842")),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x01"),
            subrec(b"UNAM", b"\x00"),
            subrec(b"UNAM", b"\x01"),
            subrec(b"UNAM", b"\x03"),
            subrec(b"UNAM", b"\x04"),
            subrec(b"UNAM", b"\x05"),
            subrec(b"UNAM", b"\x06"),
            subrec(b"UNAM", b"\x07"),
            subrec(b"UNAM", b"\x0e"),
            subrec(b"UNAM", b"\x19"),
            subrec(b"UNAM", b"\x1b"),
            subrec(b"UNAM", b"\x1d"),
            subrec(b"UNAM", b"\x1f"),
            subrec(b"XNAM", b"\x0a"),
            subrec(b"POBA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
            subrec(b"POEA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
            subrec(b"POCA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
        ],
    )

    p2 = record(
        b"PACK",
        FORM_PACK_TRAVEL_LINKED,
        [
            subrec(b"EDID", zstr("TBD_Pack_TravelToLinkedRef")),
            subrec(b"PKDT", bytes.fromhex("000000001200020000000000")),
            subrec(b"PSDT", bytes.fromhex("ffff00ffff00000000000000")),
            subrec(b"PKCU", bytes.fromhex("03000000aa6f010003000000")),
            subrec(b"ANAM", zstr("Location")),
            subrec(b"PLDT", bytes.fromhex("060000000000000020000000")),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x00"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x00"),
            subrec(b"UNAM", b"\x00"),
            subrec(b"UNAM", b"\x02"),
            subrec(b"UNAM", b"\x04"),
            subrec(b"XNAM", b"\x01"),
            subrec(b"POBA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
            subrec(b"POEA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
            subrec(b"POCA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
        ],
    )

    p3 = record(
        b"PACK",
        FORM_PACK_HOLD_LINKED,
        [
            subrec(b"EDID", zstr("TBD_Pack_HoldPositionLinkedRef")),
            subrec(b"PKDT", bytes.fromhex("0000000012040288fffe0000")),
            subrec(b"PSDT", bytes.fromhex("ffff00ffff00000000000000")),
            subrec(b"PKCU", bytes.fromhex("040000005fa8020007000000")),
            subrec(b"ANAM", zstr("Location")),
            subrec(b"PLDT", bytes.fromhex("060000000000000000020000")),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x00"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x01"),
            subrec(b"ANAM", zstr("SingleRef")),
            subrec(b"PTDA", bytes.fromhex("030000000000000000000000")),
            subrec(b"UNAM", b"\x00"),
            subrec(b"UNAM", b"\x09"),
            subrec(b"UNAM", b"\x0b"),
            subrec(b"UNAM", b"\x0c"),
            subrec(b"XNAM", b"\x0d"),
            subrec(b"POBA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
            subrec(b"POEA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
            subrec(b"POCA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
        ],
    )

    p4 = record(
        b"PACK",
        FORM_PACK_FOLLOW_LEADER,
        [
            subrec(b"EDID", zstr("TBD_Pack_FollowLeader")),
            subrec(b"PKDT", bytes.fromhex("000000001200020dffff0000")),
            subrec(b"PSDT", bytes.fromhex("ffff00ffff00000000000000")),
            subrec(b"PKCU", bytes.fromhex("060000002c9b010004000000")),
            subrec(b"ANAM", zstr("SingleRef")),
            subrec(b"PTDA", bytes.fromhex("030000000000000000000000")),
            subrec(b"ANAM", zstr("Float")),
            subrec(b"CNAM", bytes.fromhex("00000043")),
            subrec(b"ANAM", zstr("Float")),
            subrec(b"CNAM", bytes.fromhex("00008043")),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x01"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x00"),
            subrec(b"ANAM", zstr("Bool")),
            subrec(b"CNAM", b"\x00"),
            subrec(b"UNAM", b"\x00"),
            subrec(b"UNAM", b"\x01"),
            subrec(b"UNAM", b"\x02"),
            subrec(b"UNAM", b"\x04"),
            subrec(b"UNAM", b"\x06"),
            subrec(b"UNAM", b"\x08"),
            subrec(b"XNAM", b"\x05"),
            subrec(b"POBA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
            subrec(b"POEA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
            subrec(b"POCA", b""),
            subrec(b"INAM", u32(0)),
            subrec(b"PDTO", bytes(8)),
        ],
    )

    return [p1, p2, p3, p4]


def build_trauma_mgef(form_id: int, edid: str, full_name: str, primary_av: int) -> bytes:
    # ValueModifier (archetype=0), ConstantEffect (0), Self (0), Detrimental|Recover|NoDuration|NoArea|Painless
    data_152 = struct.pack(
        "<IfIiiIIfIIIIffffIiIIIIiIIIfIfIIIIIIIff",
        0x04000A06,  # flags: Recover (0x2) | Detrimental (0x4) | NoDuration (0x200) | NoArea (0x800) | Painless (1<<26 = 0x04000000)
        0.0,         # baseCost
        0,           # assocItem
        -1,          # magicSkill (None)
        -1,          # resistVar (None)
        0,           # counterCnt
        0,           # light
        0.0,         # taperWeight
        0,           # hitShader
        0,           # enchantShader
        0,           # minSkill
        0,           # spellmakingArea
        0.0,         # castingTime
        0.0,         # taperCurve
        0.0,         # taperDur
        0.0,         # secondAVWeight
        0,           # archetype (kValueModifier)
        primary_av,  # primaryAV (24=Health, 26=Stamina)
        0,           # projectile
        0,           # explosion
        0,           # castType (kConstantEffect)
        0,           # delivery (kSelf)
        -1,          # secondAV (None)
        0,           # castingArt
        0,           # hitEffectArt
        0,           # impactDataSet
        0.0,         # skillUsageMult
        0,           # dualCastArt
        1.0,         # dualCastScale
        0,           # enchantArt
        0,           # unk78
        0,           # unk7C
        0,           # equipAbility
        0,           # imageSpaceMod
        0,           # perk
        0,           # soundVol
        0.0,         # scriptAIDataScore
        0.0,         # scriptAIDataDelay
    )
    assert len(data_152) == 152
    subs = [
        subrec(b"EDID", zstr(edid)),
        subrec(b"FULL", zstr(full_name)),
        subrec(b"MDOB", u32(0x000435A5)),
        subrec(b"DATA", data_152),
        subrec(b"DNAM", zstr("Lingering battlefield wound from being rescued out of mortal bleedout (-<mag>).")),
    ]
    return record(b"MGEF", form_id, subs)


def build_trauma_spell() -> bytes:
    # Ability (spellType=1, flags=1 ManualCostCalc, castType=0 ConstantEffect, delivery=0 Self)
    spit = struct.pack("<IIIfIIffI", 0, 1, 1, 0.0, 0, 0, 0.0, 0.0, 0)
    assert len(spit) == 36
    efit_25 = struct.pack("<fII", 25.0, 0, 0)
    subs = [
        subrec(b"EDID", zstr("TBD_Spell_BleedoutTrauma")),
        subrec(b"OBND", bytes(12)),
        subrec(b"FULL", zstr("Battlefield Trauma")),
        subrec(b"DESC", zstr("Lingering wounds sustained in bleedout reduce Health and Stamina by 25 until recovered.")),
        subrec(b"SPIT", spit),
        subrec(b"EFID", u32(FORM_MGEF_TRAUMA_HP)),
        subrec(b"EFIT", efit_25),
        subrec(b"EFID", u32(FORM_MGEF_TRAUMA_ST)),
        subrec(b"EFIT", efit_25),
    ]
    return record(b"SPEL", FORM_SPEL_TRAUMA, subs)


def build_plugin(out_path: Path) -> bytes:
    fact_recs = [build_company_faction()]
    mgef_recs = [
        build_trauma_mgef(FORM_MGEF_TRAUMA_HP, "TBD_MGEF_BleedoutTraumaHP", "Wounded Vitality", 24),
        build_trauma_mgef(FORM_MGEF_TRAUMA_ST, "TBD_MGEF_BleedoutTraumaST", "Wounded Endurance", 26),
    ]
    spel_recs = [build_trauma_spell()]
    book_recs = [build_dispatch_book(), build_ledger_book()]
    npc_recs = [
        build_npc(
            form_id=FORM_NPC_DRAGONBORN,
            edid="TBD_NPC_Dragonborn",
            full_name="Hrolfrik Storm-Blade",
            short_name="Hrolfrik",
            flags=0x00000830,
            level=11,
            health_offset=60,
            stamina_offset=40,
            tplt_id=VANILLA_TPLT_STENVAR,
            race_id=VANILLA_RACE_NORD,
            class_id=VANILLA_CLASS_WARRIOR,
            csty_id=VANILLA_CSTY_BOSS_2H,
            outfit_id=VANILLA_OTFT_STUDDED,
            weapon_id=VANILLA_WEAP_STEEL_GREATSWORD,
            confidence=4,
            assistance=2,
            factions=[(FORM_FACT_COMPANY, 1)],
            voice_type_id=VANILLA_VTYP_MALE_BRUTE,
        ),
        build_npc(
            form_id=FORM_NPC_CAND_VANGUARD,
            edid="TBD_NPC_CandVanguard",
            full_name="Torbjorn Iron-Shield",
            short_name="Torbjorn",
            flags=0x00000030,
            level=8,
            health_offset=30,
            stamina_offset=20,
            tplt_id=VANILLA_TPLT_VORSTAG,
            race_id=VANILLA_RACE_NORD,
            class_id=VANILLA_CLASS_WARRIOR,
            csty_id=VANILLA_CSTY_MELEE_LVL1,
            outfit_id=VANILLA_OTFT_STUDDED,
            weapon_id=VANILLA_WEAP_STEEL_BATTLEAXE,
            confidence=3,
            assistance=2,
            factions=[],
        ),
        build_npc(
            form_id=FORM_NPC_CAND_RANGED,
            edid="TBD_NPC_CandRanged",
            full_name="Astrid Swift-String",
            short_name="Astrid",
            flags=0x00000031,
            level=8,
            health_offset=10,
            stamina_offset=30,
            tplt_id=VANILLA_TPLT_JENASSA,
            race_id=VANILLA_RACE_DARK_ELF,
            class_id=VANILLA_CLASS_COMBAT_RANGER,
            csty_id=VANILLA_CSTY_MISSILE,
            outfit_id=VANILLA_OTFT_STUDDED,
            weapon_id=VANILLA_WEAP_HUNTING_BOW,
            confidence=3,
            assistance=2,
            factions=[],
        ),
        build_npc(
            form_id=FORM_NPC_CAND_HEALER,
            edid="TBD_NPC_CandHealer",
            full_name="Bror Dawn-Keeper",
            short_name="Bror",
            flags=0x00000030,
            level=8,
            health_offset=15,
            stamina_offset=15,
            tplt_id=VANILLA_TPLT_MARCURIO,
            race_id=VANILLA_RACE_IMPERIAL,
            class_id=VANILLA_CLASS_MYSTIC,
            csty_id=VANILLA_CSTY_MAGIC,
            outfit_id=VANILLA_OTFT_STUDDED,
            weapon_id=None,
            confidence=2,
            assistance=2,
            factions=[],
        ),
        build_npc(
            form_id=FORM_NPC_CAND_SCOUT,
            edid="TBD_NPC_CandScout",
            full_name="Svenja Trail-Eye",
            short_name="Svenja",
            flags=0x00000031,
            level=8,
            health_offset=20,
            stamina_offset=35,
            tplt_id=VANILLA_TPLT_LYDIA,
            race_id=VANILLA_RACE_NORD,
            class_id=VANILLA_CLASS_COMBAT_RANGER,
            csty_id=VANILLA_CSTY_MISSILE,
            outfit_id=VANILLA_OTFT_STUDDED,
            weapon_id=VANILLA_WEAP_HUNTING_BOW,
            confidence=3,
            assistance=2,
            factions=[],
        ),
    ]
    dial_blobs = [build_rumor_dial_and_info()] + build_db_dialog_topics()
    qust_recs = [
        build_quest_stub(FORM_QUST_RUMORS, "TBD_Rumor"),
        build_quest_stub(FORM_QUST_DB_DIALOG, "TBD_DB"),
    ]
    pack_recs = build_packages()
    dlbr_recs = [
        build_branch(FORM_DLBR_INN_RUMOR, "TBD_InnRumorBranch", FORM_QUST_RUMORS, FORM_DIAL_INN_RUMOR),
        build_branch(FORM_DLBR_DB_STATUS, "TBD_DBStatusBranch", FORM_QUST_DB_DIALOG, FORM_DIAL_DB_STATUS),
        build_branch(FORM_DLBR_DB_INTEL, "TBD_DBIntelBranch", FORM_QUST_DB_DIALOG, FORM_DIAL_DB_INTEL),
        build_branch(FORM_DLBR_DB_JOIN, "TBD_DBJoinBranch", FORM_QUST_DB_DIALOG, FORM_DIAL_DB_JOIN),
        build_branch(FORM_DLBR_DB_POLL, "TBD_DBPollBranch", FORM_QUST_DB_DIALOG, FORM_DIAL_DB_POLL),
        build_branch(FORM_DLBR_DB_ORDER, "TBD_DBOrderBranch", FORM_QUST_DB_DIALOG, FORM_DIAL_DB_ORDER),
        build_branch(FORM_DLBR_DB_ROUTINE, "TBD_DBRoutineBranch", FORM_QUST_DB_DIALOG, FORM_DIAL_DB_ROUTINE),
        build_branch(FORM_DLBR_DB_FACTION, "TBD_DBFactionBranch", FORM_QUST_DB_DIALOG, FORM_DIAL_DB_FACTION),
    ]

    # Canonical Skyrim.esm top-level GRUP order:
    #   FACT -> MGEF -> SPEL -> BOOK -> NPC_ -> DIAL -> QUST -> PACK -> DLBR
    groups = [
        grup(b"FACT", fact_recs),
        grup(b"MGEF", mgef_recs),
        grup(b"SPEL", spel_recs),
        grup(b"BOOK", book_recs),
        grup(b"NPC_", npc_recs),
        grup(b"DIAL", dial_blobs),
        grup(b"QUST", qust_recs),
        grup(b"PACK", pack_recs),
        grup(b"DLBR", dlbr_recs),
    ]

    # Count every top-level GRUP + every record + nested Type-7 GRUP + INFO
    num_records = (
        len(groups)
        + len(fact_recs)
        + len(mgef_recs)
        + len(spel_recs)
        + len(book_recs)
        + len(npc_recs)
        + (len(dial_blobs) * 3)  # each DIAL has 1 DIAL + 1 Type-7 GRUP + 1 INFO
        + len(qust_recs)
        + len(pack_recs)
        + len(dlbr_recs)
    )
    tes4_subs = [
        subrec(b"HEDR", struct.pack("<fII", 1.70, num_records, NEXT_OBJECT_ID)),
        subrec(b"CNAM", zstr("Kirk LaSalle")),
        subrec(
            b"SNAM",
            zstr(
                "True Blood Dovahkiin thin ESL data stub "
                "(zero vanilla record edits, zero Papyrus VMAD)."
            ),
        ),
        subrec(b"MAST", zstr("Skyrim.esm")),
        subrec(b"DATA", struct.pack("<Q", 0)),
    ]
    tes4 = record(b"TES4", 0, tes4_subs, flags=TES4_LIGHT_MASTER_FLAGS)
    blob = tes4 + b"".join(groups)

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(blob)
    return blob


def verify_plugin(path: Path) -> None:
    data = path.read_bytes()
    rtype, rsize, rflags, _, _, _, rver, _ = struct.unpack_from("<4sIIIHHHH", data, 0)
    assert rtype == b"TES4", f"Expected TES4, got {rtype}"
    assert rflags == TES4_LIGHT_MASTER_FLAGS, f"Expected 0x{TES4_LIGHT_MASTER_FLAGS:X}, got 0x{rflags:X}"
    assert rver == SSE_FORM_VERSION, f"Expected FormVersion {SSE_FORM_VERSION}, got {rver}"

    tes4_body = data[24 : 24 + rsize]
    masters: list[str] = []
    hedr_count = 0
    p = 0
    while p < len(tes4_body):
        st = tes4_body[p : p + 4]
        sl = struct.unpack_from("<H", tes4_body, p + 4)[0]
        sd = tes4_body[p + 6 : p + 6 + sl]
        p += 6 + sl
        if st == b"MAST":
            masters.append(sd.rstrip(b"\x00").decode("latin1"))
        elif st == b"HEDR":
            ver, hedr_count, _ = struct.unpack_from("<fII", sd, 0)
            assert abs(ver - 1.70) < 0.01
    assert masters == ["Skyrim.esm"], f"Expected Skyrim.esm only, got {masters}"

    seen_top_grups: list[str] = []
    seen_records: list[tuple[str, int, str, str]] = []
    grup_count = 0

    def walk_range(start_pos: int, end_pos: int, depth: int = 0) -> None:
        nonlocal grup_count
        p2 = start_pos
        while p2 < end_pos:
            tag = data[p2 : p2 + 4]
            if tag == b"GRUP":
                gs = struct.unpack_from("<I", data, p2 + 4)[0]
                gtype = struct.unpack_from("<I", data, p2 + 12)[0]
                if depth == 0 and gtype == 0:
                    seen_top_grups.append(data[p2 + 8 : p2 + 12].decode("latin1"))
                grup_count += 1
                walk_range(p2 + 24, p2 + gs, depth + 1)
                p2 += gs
            else:
                rt, rs, _, rform, _, _, rv, _ = struct.unpack_from("<4sIIIHHHH", data, p2)
                assert rv == SSE_FORM_VERSION
                assert 0x01000800 <= rform <= 0x01000FFF, f"FormID 0x{rform:08X} outside ESL compact range"
                rbody = data[p2 + 24 : p2 + 24 + rs]
                p2 += 24 + rs
                sp = 0
                edid = ""
                full = ""
                pack_subtags: set[bytes] = set()
                last_anam = ""
                mgef_flags = None
                npc_tplt = None
                npc_rnam = None
                npc_vtck = None
                while sp < len(rbody):
                    st = rbody[sp : sp + 4]
                    sl = struct.unpack_from("<H", rbody, sp + 4)[0]
                    sp += 6
                    if st == b"XXXX":
                        sl = struct.unpack_from("<I", rbody, sp)[0]
                        sp += 4
                        st = rbody[sp : sp + 4]
                        sp += 6
                    sd = rbody[sp : sp + sl]
                    sp += sl
                    assert st != b"VMAD", f"Record {edid} must not contain Papyrus VMAD!"
                    if rt == b"PACK":
                        pack_subtags.add(st)
                        if st == b"ANAM":
                            last_anam = sd.rstrip(b"\x00").decode("latin1")
                        elif st == b"CNAM" and last_anam == "Bool":
                            assert sd in (b"\x00", b"\x01"), (
                                f"PACK {edid} Bool CNAM must be 0x00 or 0x01, got {sd!r}"
                            )
                    if rt == b"MGEF" and st == b"DATA":
                        mgef_flags = struct.unpack_from("<I", sd, 0)[0]
                    if rt == b"NPC_":
                        if st == b"TPLT":
                            npc_tplt = struct.unpack_from("<I", sd, 0)[0]
                        elif st == b"RNAM":
                            npc_rnam = struct.unpack_from("<I", sd, 0)[0]
                        elif st == b"VTCK":
                            npc_vtck = struct.unpack_from("<I", sd, 0)[0]
                    if st == b"EDID":
                        edid = sd.rstrip(b"\x00").decode("latin1")
                    elif st == b"FULL":
                        full = sd.rstrip(b"\x00").decode("windows-1252")
                    elif rt == b"BOOK" and st == b"DESC":
                        assert all(b < 128 for b in sd), f"BOOK {edid} DESC must be pure ASCII!"
                if rt == b"PACK":
                    assert b"PKDT" in pack_subtags and b"PKCU" in pack_subtags, (
                        f"PACK {edid} missing PKDT/PKCU structure!"
                    )
                if rt == b"MGEF":
                    assert mgef_flags == 0x04000A06, (
                        f"MGEF {edid} flags mismatch: 0x{mgef_flags or 0:08X} != 0x04000A06"
                    )
                if rt == b"NPC_":
                    if rform == FORM_NPC_DRAGONBORN:
                        assert npc_vtck == VANILLA_VTYP_MALE_BRUTE, (
                            f"NPC_ {edid} VTCK mismatch: 0x{npc_vtck or 0:08X} != 0x{VANILLA_VTYP_MALE_BRUTE:08X}"
                        )
                    elif rform == FORM_NPC_CAND_RANGED:
                        assert npc_tplt == VANILLA_TPLT_JENASSA and npc_rnam == VANILLA_RACE_DARK_ELF, (
                            f"NPC_ {edid} TPLT/RNAM mismatch: 0x{npc_tplt or 0:08X}/0x{npc_rnam or 0:08X}"
                        )
                    elif rform == FORM_NPC_CAND_SCOUT:
                        assert npc_tplt == VANILLA_TPLT_LYDIA and npc_rnam == VANILLA_RACE_NORD, (
                            f"NPC_ {edid} TPLT/RNAM mismatch: 0x{npc_tplt or 0:08X}/0x{npc_rnam or 0:08X}"
                        )
                seen_records.append((rt.decode(), rform, edid, full))
        assert p2 == end_pos, f"GRUP size mismatch at {p2} vs {end_pos}"

    walk_range(24 + rsize, len(data))

    expected_order = ["FACT", "MGEF", "SPEL", "BOOK", "NPC_", "DIAL", "QUST", "PACK", "DLBR"]
    assert seen_top_grups == expected_order, f"Unexpected GRUP order: {seen_top_grups}"
    assert hedr_count == grup_count + len(seen_records), (
        f"HEDR record count mismatch: {hedr_count} vs {grup_count + len(seen_records)}"
    )

    print(
        f"Verified {path} ({len(data)} bytes) | ESL=YES (0x{rflags:08X}) | "
        f"FormVer={SSE_FORM_VERSION} | Masters={masters} | GRUPs={seen_top_grups} | Zero Papyrus"
    )
    for rt, fid, edid, full in seen_records:
        print(f"  {rt}  0x{fid:08X}  {edid:30s}  '{full}'")


def build_seq_file(out_path: Path, quest_form_ids: list[int]) -> None:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    blob = b"".join(struct.pack("<I", fid) for fid in quest_form_ids)
    out_path.write_bytes(blob)
    assert out_path.read_bytes() == blob and len(blob) == 4 * len(quest_form_ids)


def build_silent_timing_wav(out_path: Path, duration_sec: float = 5.5) -> None:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    sample_rate = 44100
    num_frames = int(sample_rate * duration_sec)
    with wave.open(str(out_path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sample_rate)
        wf.writeframes(b"\x00\x00" * num_frames)


def main() -> int:
    verify_only = "--verify-only" in sys.argv[1:]
    repo_root = Path(__file__).resolve().parent.parent
    data_root = repo_root / "skyrim" / "Data"
    out_path = data_root / "TrueBloodDovahkiin.esl"
    seq_path = data_root / "SEQ" / "TrueBloodDovahkiin.seq"

    if verify_only:
        verify_plugin(out_path)
        seq_bytes = seq_path.read_bytes()
        expected_seq = struct.pack("<II", FORM_QUST_RUMORS, FORM_QUST_DB_DIALOG)
        assert seq_bytes == expected_seq, f"Unexpected SEQ bytes: {seq_bytes.hex()}"
        print(f"Verified SEQ file: {seq_path} ({len(seq_bytes)} bytes, quests=0x{FORM_QUST_RUMORS:08X},0x{FORM_QUST_DB_DIALOG:08X})")
        return 0

    build_plugin(out_path)
    verify_plugin(out_path)

    build_seq_file(seq_path, [FORM_QUST_RUMORS, FORM_QUST_DB_DIALOG])
    print(f"Generated SEQ file: {seq_path} ({seq_path.stat().st_size} bytes, quests=0x{FORM_QUST_RUMORS:08X},0x{FORM_QUST_DB_DIALOG:08X})")

    # Clean-room timing WAVs for Skyrim innkeeper voice types
    voice_types = (
        "MaleBrute",
        "MaleCommoner",
        "MaleCommonerAccented",
        "MaleNord",
        "MaleYoungEager",
        "FemaleCommoner",
        "FemaleNord",
        "FemaleSultry",
        "FemaleYoungEager",
        "FemaleUniqueDelphine",
        "MaleArgonian",
        "FemaleArgonian",
    )
    voice_root = data_root / "Sound" / "Voice" / "TrueBloodDovahkiin.esl"
    wav_name = "tbd_rumor_tbd_askdb_00000823_1.wav"
    for vtype in voice_types:
        wav_path = voice_root / vtype / wav_name
        build_silent_timing_wav(wav_path, duration_sec=5.5)

    # Clean-room timing WAVs for Hrolfrik Dragonborn dialogue across primary Nord/custom voices
    db_voice_types = ("MaleBrute", "MaleNord", "FemaleNord")
    db_wav_names = (
        "tbd_db_tbd_dbhello_00000827_1.wav",
        "tbd_db_tbd_dbstatus_00000829_1.wav",
        "tbd_db_tbd_dbintel_0000082b_1.wav",
        "tbd_db_tbd_dbjoin_0000082d_1.wav",
        "tbd_db_tbd_dbpoll_0000082f_1.wav",
        "tbd_db_tbd_dborder_00000835_1.wav",
        "tbd_db_tbd_dbroutine_0000083c_1.wav",
        "tbd_db_tbd_dbfaction_0000083f_1.wav",
    )
    for vtype in db_voice_types:
        for wname in db_wav_names:
            build_silent_timing_wav(voice_root / vtype / wname, duration_sec=3.5)

    print(
        f"Generated {len(voice_types)} rumor WAVs + {len(db_voice_types) * len(db_wav_names)} DB dialogue WAVs in {voice_root}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
