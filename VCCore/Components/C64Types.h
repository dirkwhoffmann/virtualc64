// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------
/// @file

#pragma once

#include "BasicTypes.h"
#include "utl/abilities/Compressible.h"

namespace vc64 {

//
// Type aliases
//

/// Emulator time in master clock cycles
typedef i64 Cycle;


//
// Enumerations
//

/// Predefined C64 model.
enum class ModelPreset : long
{
    PAL,      ///< C64 (PAL)
    PAL_II,   ///< C64 II (PAL)
    PAL_OLD,  ///< Early C64 (PAL)
    NTSC,     ///< C64 (NTSC)
    NTSC_II,  ///< C64 II (NTSC)
    NTSC_OLD  ///< Early C64 (NTSC)
};

struct ModelPresetEnum : utl::Reflectable<ModelPresetEnum, ModelPreset> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(ModelPreset::NTSC_OLD);

    static const char *_key(ModelPreset value)
    {
        switch (value) {

            case ModelPreset::PAL:       return "PAL";
            case ModelPreset::PAL_II:    return "PAL_II";
            case ModelPreset::PAL_OLD:   return "PAL_OLD";
            case ModelPreset::NTSC:      return "NTSC";
            case ModelPreset::NTSC_II:   return "NTSC_II";
            case ModelPreset::NTSC_OLD:  return "NTSC_OLD";
        }
        return "???";
    }
    
    static const char *help(ModelPreset value)
    {
        switch (value) {

            case ModelPreset::PAL:       return "C64 (PAL)";
            case ModelPreset::PAL_II:    return "C64 II (PAL)";
            case ModelPreset::PAL_OLD:   return "Early C64 (PAL)";
            case ModelPreset::NTSC:      return "C64 (NTSC)";
            case ModelPreset::NTSC_II:   return "C64 II (NTSC)";
            case ModelPreset::NTSC_OLD:  return "Early C64 (NTSC)";
        }
        return "???";
    }
};

/// Predefined monitor.
enum class MonitorPreset : long
{
    TFT,        ///< Modern flat panel display
    CRT         ///< Cathode ray tube monitor
};

struct MonitorPresetEnum : utl::Reflectable<MonitorPresetEnum, MonitorPreset>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(MonitorPreset::CRT);

    static const char *_key(MonitorPreset value)
    {
        switch (value) {

            case MonitorPreset::TFT:  return "TFT";
            case MonitorPreset::CRT:  return "CRT";
        }
        return "???";
    }
    static const char *help(MonitorPreset value)
    {
        switch (value) {

            case MonitorPreset::TFT:  return "Flat panel display";
            case MonitorPreset::CRT:  return "Cathode ray tube monitor";
        }
        return "???";
    }
};

/// Predefined usage profile.
enum class ProfilePreset : long
{
    DEFAULT,        ///< Standard settings
    GAMING,         ///< Optimized for games
    ACCELERATED     ///< Optimized for speed
};

struct ProfilePresetEnum : utl::Reflectable<ProfilePresetEnum, ProfilePreset>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(ProfilePreset::ACCELERATED);

    static const char *_key(ProfilePreset value)
    {
        switch (value) {

            case ProfilePreset::DEFAULT:      return "DEFAULT";
            case ProfilePreset::GAMING:       return "GAMING";
            case ProfilePreset::ACCELERATED:  return "ACCELERATED";
        }
        return "???";
    }
    static const char *help(ProfilePreset value)
    {
        switch (value) {

            case ProfilePreset::DEFAULT:      return "Standard settings";
            case ProfilePreset::GAMING:       return "Optimized for games";
            case ProfilePreset::ACCELERATED:  return "Optimized for speed";
        }
        return "???";
    }
};

/// Warp mode selection
enum class Warp : long
{
    AUTO,
    NEVER,
    ALWAYS
};

struct WarpEnum : utl::Reflectable<WarpEnum, Warp>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Warp::ALWAYS);

    static const char *_key(Warp value)
    {
        switch (value) {

            case Warp::AUTO:     return "AUTO";
            case Warp::NEVER:    return "NEVER";
            case Warp::ALWAYS:   return "ALWAYS";
        }
        return "???";
    }
    
    static const char *help(Warp value)
    {
        return "";
    }
};

/// Slots of the event scheduler
enum EventSlot : long
{
    // Primary slots
    SLOT_CIA1,                           ///< CIA 1 execution
    SLOT_CIA2,                           ///< CIA 2 execution
    SLOT_SEC,                            ///< Enables secondary slots

    // Secondary slots
    SLOT_SER,                            ///< Serial port (IEC bus)
    SLOT_DAT,                            ///< Datasette execution
    SLOT_TER,                            ///< Enables tertiary slots

    // Tertiary slots
    SLOT_EXP,                            ///< Expansion port
    SLOT_TXD,                            ///< Serial data out (RS232)
    SLOT_RXD,                            ///< Serial data in (RS232)
    SLOT_MOT,                            ///< Datasette motor
    SLOT_DC8,                            ///< Disk change (Drive 8)
    SLOT_DC9,                            ///< Disk change (Drive 9)
    SLOT_SNP,                            ///< Snapshots
    SLOT_KEY,                            ///< Auto-typing
    SLOT_DBG,                            ///< Debugging (Regression tester)
    SLOT_ALA,                            ///< Alarms (set by the GUI)
    SLOT_INS,                            ///< Handles periodic calls to inspect()
    SLOT_BTR,                            ///< Beam traps (keep last, not in snapshots)

    SLOT_COUNT
};
// typedef SLOT EventSlot;

struct EventSlotEnum : utl::Reflectable<EventSlotEnum, EventSlot>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = SLOT_COUNT - 1;

    static long count() { return SLOT_COUNT; }
    
    static const char *_key(long value)
    {
        switch (value) {

            case SLOT_CIA1:     return "CIA1";
            case SLOT_CIA2:     return "CIA2";
            case SLOT_SEC:      return "SEC";

            case SLOT_SER:      return "SER";
            case SLOT_DAT:      return "DAT";
            case SLOT_TER:      return "TER";

            case SLOT_EXP:      return "EXP";
            case SLOT_TXD:      return "TXD";
            case SLOT_RXD:      return "RXD";
            case SLOT_MOT:      return "MOT";
            case SLOT_DC8:      return "DC8";
            case SLOT_DC9:      return "DC9";
            case SLOT_SNP:      return "SNP";
            case SLOT_KEY:      return "KEY";
            case SLOT_DBG:      return "DBG";
            case SLOT_ALA:      return "ALA";
            case SLOT_INS:      return "INS";
            case SLOT_BTR:      return "BTR";

            case SLOT_COUNT:    return "???";
        }
        return "???";
    }
    
    static const char *help(EventSlot value)
    {
        switch (value) {

            case SLOT_CIA1:     return "CIA 1";
            case SLOT_CIA2:     return "CIA 2";
            case SLOT_SEC:      return "Next Secondary Event";

            case SLOT_SER:      return "Serial Port";
            case SLOT_DAT:      return "Datasette Data";
            case SLOT_TER:      return "Next Tertiary Event";

            case SLOT_EXP:      return "Expansion Port";
            case SLOT_TXD:      return "RS232 Out";
            case SLOT_RXD:      return "RS232 In";
            case SLOT_MOT:      return "Datasette Motor";
            case SLOT_DC8:      return "Disk Change Drive 8";
            case SLOT_DC9:      return "Disk Change Drive 9";
            case SLOT_SNP:      return "Snapshots";
            case SLOT_KEY:      return "Auto Typing";
            case SLOT_DBG:      return "Debugger";
            case SLOT_ALA:      return "Alarms";
            case SLOT_INS:      return "Inspector";
            case SLOT_BTR:      return "Beam Traps";

            case SLOT_COUNT:    return "???";
        }
        return "???";
    }
};

/// Events that can be scheduled in the event slots
enum EventID : u8 // _i8(EventID)
{
    EVENT_NONE          = 0,

    //
    // Events in the primary event table
    //

    // CIA slots
    CIA_EXECUTE         = 1,
    CIA_WAKEUP,
    CIA_EVENT_COUNT,

    // SEC slot
    SEC_TRIGGER         = 1,
    SEC_EVENT_COUNT,

    //
    // Events in secondary event table
    //

    // SER slot
    SER_UPDATE          = 1,
    SER_EVENT_COUNT,

    // DAT slot
    DAT_EXECUTE         = 1,
    DAT_EVENT_COUNT,

    // SEC slot
    TER_TRIGGER         = 1,
    TER_EVENT_COUNT,

    //
    // Events in tertiary event table
    //

    // Expansion port
    EXP_REU_INITIATE    = 1,
    EXP_REU_PREPARE,
    EXP_REU_STASH,
    EXP_REU_FETCH,
    EXP_REU_SWAP,
    EXP_REU_VERIFY,
    EXP_REU_AUTOLOAD,
    EXP_REU_FINALIZE,
    EXP_EVENT_COUNT,

    // Serial data out (RS232)
    TXD_BIT             = 1,
    TXD_EVENT_COUNT,

    // Serial data in (RS232)
    RXD_BIT             = 1,
    RXD_EVENT_COUT,

    // Datasette motor
    MOT_START           = 1,
    MOT_STOP,
    MOT_EVENT_COUNT,

    // Disk change
    DCH_INSERT          = 1,
    DCH_EJECT,
    DCH_EVENT_COUNT,

    // Snapshots
    SNP_TAKE             = 1,
    SNP_EVENT_COUNT,

    // Auto typing
    KEY_AUTO_TYPE       = 1,
    KEY_EVENT_COUNT,

    // Alarm event slot
    DBG_WATCHDOG        = 1,
    DBG_EVENT_COUNT,

    // Beam trap slot
    BTR_TRIGGER         = 1,
    BTR_EVENT_COUNT,

    // Alarm event slot
    ALA_TRIGGER         = 1,
    ALA_EVENT_COUNT,

    // Inspector slot
    INS_INSPECT         = 1,
    INS_EVENT_COUNT
};


//
// Structures
//

/// Configuration of the C64 component
typedef struct
{
    /// After a reset, the emulator runs in warp mode for this amout of seconds
    isize warpBoot;
    
    /// Warp mode
    Warp warpMode;
    
    /// Emulator speed in percent (100 is native speed)
    isize speedBoost;
    
    /// Vertical Synchronization
    bool vsync;
    
    /// Number of run-ahead frames (0 = run-ahead is disabled)
    isize runAhead;
}
C64Config;

/// Description of an installed ROM
typedef struct
{
    u32 crc32;                              ///< CRC32 checksum
    u64 fnv64;                              ///< FNV-64 checksum

    const char *title;                      ///< Title of the ROM
    const char *subtitle;                   ///< Subtitle of the ROM
    const char *revision;                   ///< Revision of the ROM

    bool isCommodoreRom;                    ///< The ROM is an original Commodore ROM
    bool isPatchedRom;                      ///< The ROM is a patched variant
    bool isMega65Rom;                       ///< The ROM is an OpenROM of the MEGA65 project
}
RomInfo;

/// State of a single event slot
typedef struct
{
    EventSlot slot;                         ///< The event slot
    EventID eventId;                        ///< Identifier of the scheduled event (0 if the slot is empty)
    const char *eventName;                  ///< Name of the scheduled event

    // Trigger cycle of the event
    Cycle trigger;                       ///< Trigger cycle of the event
    Cycle triggerRel;                       ///< Time until the event triggers (in cycles)

    /// Trigger frame relative to the current frame
    long frameRel;

    // The trigger cycle translated to a beam position.
    long vpos;                           ///< Raster line at which the event triggers
    long hpos;                              ///< Raster cycle at which the event triggers
}
EventSlotInfo;

/// State of the C64 component
typedef struct
{
    Cycle cpuProgress;                      ///< CPU clock (in cycles)
    Cycle cia1Progress;                     ///< Clock of CIA 1 (in cycles)
    Cycle cia2Progress;                     ///< Clock of CIA 2 (in cycles)
    i64 frame;                              ///< Frame number
    long vpos;                              ///< Vertical beam position (raster line)
    long hpos;                              ///< Horizontal beam position (raster cycle)

    /// Events
    EventSlotInfo slotInfo[SLOT_COUNT];
}
C64Info;

/// Flags that are set to request actions of the run loop
typedef u32 RunLoopFlags;

namespace RL {

/// Stop the run loop
constexpr u32 STOP          = (1 << 0);
/// Switch on warp mode
constexpr u32 WARP_ON       = (1 << 1);
/// Switch off warp mode
constexpr u32 WARP_OFF      = (1 << 2);
/// A breakpoint was reached
constexpr u32 BREAKPOINT    = (1 << 3);
/// A watchpoint was reached
constexpr u32 WATCHPOINT    = (1 << 4);
/// The CPU jammed
constexpr u32 CPU_JAM       = (1 << 5);
/// Execute a single instruction
constexpr u32 SINGLE_STEP   = (1 << 6);
/// Execute a single cycle
constexpr u32 SINGLE_CYCLE  = (1 << 7);
/// Run until the end of the raster line
constexpr u32 FINISH_LINE   = (1 << 8);
/// Run until the end of the frame
constexpr u32 FINISH_FRAME  = (1 << 9);
/// Record the cycle for the logic analyzer (stays set while it is connected)
constexpr u32 LOGIC_ANALYZER = (1 << 10);
/// A beam trap was reached
constexpr u32 BEAMTRAP      = (1 << 11);
}

}
