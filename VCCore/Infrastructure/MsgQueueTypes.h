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
#include <exception>

namespace vc64 {

//
// Enumerations
//

/// Emulator message
enum class Msg : long
{
    NONE,               ///< Unclassified

    // Execution state
    CONFIG,             ///< A configuration request has been carried out (the exception is attached if it failed)
    POWER,              ///< The emulator has been powered on or off
    RUN,                ///< The emulator has entered ExecState::RUNNING
    PAUSE,              ///< The emulator has entered ExecState::PAUSED
    STEP,               ///< The emulator has stepped a single instruction
    EOL_REACHED,        ///< The emulator has been paused at the end of the current line
    EOF_REACHED,        ///< The emulator has been paused at the end of the current frame
    RESET,              ///< The emulator has been reset
    SHUTDOWN,           ///< The emulator has been shut down
    ABORT,              ///< The emulator requests the GUI to quit the app
    WARP,               ///< The emulator has entered or exited warp mode
    TRACK,              ///< The emulator has entered or exited track mode
    MUTE,               ///< The emulator has been muted or unmuted
    EASTER_EGG,         ///< The easter egg was triggered
    // Retro shell
    RSH_CLOSE,          ///< RetroShell has been closed
    RSH_UPDATE,         ///< RetroShell has generated new output
    RSH_SWITCH,         ///< RetroShell has switched to another console
    RSH_DEBUGGER,       ///< DEPRECATED: The RetroShell debugger has been opend or closed
    RSH_WAIT,           ///< A wait command has suspended a job (value = shell, value2 = job)
    RSH_ERROR,          ///< A job has been aborted due to an error (value = shell, value2 = job)
    RSH_DONE,           ///< A job has been completed (value = shell, value2 = job)

    // CPU
    GUARD_UPDATED,      ///< A guard list has been modified (value = GuardType)
    BREAKPOINT_REACHED, ///< A breakpoint has been reached
    WATCHPOINT_REACHED, ///< A watchpoint has been reached
    BEAMTRAP_REACHED,   ///< A beam trap has been reached
    CPU_JUMPED,         ///< The program counter has been modified manually
    CPU_JAMMED,         ///< The CPU has halted due to an illegal instruction

    // VIC
    VIDEO_FORMAT,       ///< The video format has changed (value = 0 for PAL, 1 for NTSC)

    // Serial Port (IEC Bus)
    SER_BUSY,           ///< The IEC bus is transferring data
    SER_IDLE,           ///< The IEC bus has returned to idle state

    // Monitor
    MON_SETTING,        ///< The monitor configuration has changed
    SHADER_SETTING,     ///< The shader settings have changed (see ShaderSettingsAPI)
    
    // Floppy drives
    DRIVE_CONNECT,      ///< A floppy drive has been connected or disconnected
    DRIVE_POWER,        ///< The emulator has been powered on
    DRIVE_POWER_SAVE,   ///< Fast paths have been enabled or disabled
    DRIVE_READ,         ///< The floopy drive has switched to read mode
    DRIVE_WRITE,        ///< The floppy drive has switched to write mode
    DRIVE_LED,          ///< The green drive LED has switched on or off
    DRIVE_MOTOR,        ///< The disk has started or stopped spinning
    DRIVE_STEP,         ///< The drive head has stepped
    DISK_INSERT,        ///< A disk has been inserted (carries the exception if it failed)
    DISK_EJECT,         ///< A disk has been ejected
    DISK_PROTECTED,     ///< The write protection status has changed
    DISK_MODIFIED,      ///< The disk needs saving
    FILE_FLASHED,       ///< A file has been flashed into memory (carries the exception if it failed)

    // Datasette
    VC1530_CONNECT,     ///< A datasette has been connected or disconnected
    VC1530_TAPE,        ///< A tape has been inserted or ejected (carries the exception if inserting failed)
    VC1530_PLAY,        ///< The play key has been pressed
    VC1530_MOTOR,       ///< The drive motor has started or stopped
    VC1530_COUNTER,     ///< The tape counter has stepped

    // Expansion port
    CRT_ATTACHED,       ///< A cartridge has been plugged into the expansion port (carries the exception if it failed)

    // Keyboard
    KB_PRESS,           ///< A key has been pressed
    KB_RELEASE,         ///< A key has been released
    KB_LOCK,            ///< A key has been locked
    KB_UNLOCK,          ///< A key has been unlocked

    // Mouse
    SHAKING,            ///< A shaking mouse has been detected

    // Snapshots
    ROM_LOADED,         ///< A ROM has been loaded (value = RomType, or -1 if unknown; carries the exception if it failed)
    SNAPSHOT_RESTORED,  ///< A snapshot has been restored (carries the exception if it failed)
    SNAPSHOT_SAVED,     ///< A snapshot has been saved into the machine's RVM (carries the exception if it failed)

    // Workspaces
    WORKSPACE_LOADED,   ///< A workspace has been loaded

    // Hibernation
    HIBERNATED,         ///< The machine has been hibernated (carries the exception if it failed)

    // Virtual machines
    RVM_CHANGED,        ///< The machine is stored in another RVM now (see C64API::getRVMInfo)
    RVM_UPDATED,        ///< The machine's RVM has been written, or its manifest re-read (see C64API::getRVMInfo)

    // Command queue
    QUEUE_FULL,         ///< The command queue is full and commands are dropped

    // Debugging
    XRAY,          ///< The X-Ray debugger has been started or stopped

    // Scheduled alarms
    ALARM,              ///< A user-set alarm event has fired
    RS232,              ///< RS232 activity (DEPRECATED)
    RS232_IN,           ///< RS232 adapter has received data
    RS232_OUT,          ///< RS232 adapter has sent data

    // Remote server
    SRV_STATE,          ///< A remote server has switched state
    SRV_RECEIVE,        ///< A remote server has received a packet (value = ServerType, value2 = sequence number)
    SRV_SEND            ///< A remote server has sent a packet (value = ServerType, value2 = sequence number)
};

struct MsgEnum : utl::Reflectable<MsgEnum, Msg> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Msg::SRV_SEND);

    static const char *_key(Msg value)
    {
        switch (value) {

            case Msg::NONE:                  return "NONE";

            case Msg::CONFIG:                return "CONFIG";
            case Msg::POWER:                 return "POWER";
            case Msg::RUN:                   return "RUN";
            case Msg::PAUSE:                 return "PAUSE";
            case Msg::STEP:                  return "STEP";
            case Msg::EOL_REACHED:              return "EOL_REACHED";
            case Msg::EOF_REACHED:              return "EOF_REACHED";
            case Msg::RESET:                 return "RESET";
            case Msg::SHUTDOWN:              return "SHUTDOWN";
            case Msg::ABORT:                 return "ABORT";
            case Msg::WARP:                  return "WARP";
            case Msg::TRACK:                 return "TRACK";
            case Msg::MUTE:                  return "MUTE";
            case Msg::EASTER_EGG:            return "EASTER_EGG";
                
            case Msg::RSH_CLOSE:             return "RSH_CLOSE";
            case Msg::RSH_UPDATE:            return "RSH_UPDATE";
            case Msg::RSH_SWITCH:            return "RSH_SWITCH";
            case Msg::RSH_DEBUGGER:          return "RSH_DEBUGGER";
            case Msg::RSH_WAIT:              return "RSH_WAIT";
            case Msg::RSH_ERROR:             return "RSH_ERROR";
            case Msg::RSH_DONE:              return "RSH_DONE";
                
            case Msg::GUARD_UPDATED:         return "GUARD_UPDATED";
            case Msg::BREAKPOINT_REACHED:    return "BREAKPOINT_REACHED";
            case Msg::WATCHPOINT_REACHED:    return "WATCHPOINT_REACHED";
            case Msg::BEAMTRAP_REACHED:      return "BEAMTRAP_REACHED";
            case Msg::CPU_JUMPED:            return "CPU_JUMPED";
            case Msg::CPU_JAMMED:            return "CPU_JAMMED";

            case Msg::VIDEO_FORMAT:          return "VIDEO_FORMAT";

            case Msg::SER_BUSY:              return "SER_BUSY";
            case Msg::SER_IDLE:              return "SER_IDLE";

            case Msg::MON_SETTING:           return "MON_SETTING";
            case Msg::SHADER_SETTING:        return "SHADER_SETTING";

            case Msg::DRIVE_CONNECT:         return "DRIVE_CONNECT";
            case Msg::DRIVE_POWER:           return "DRIVE_POWER";
            case Msg::DRIVE_POWER_SAVE:      return "DRIVE_POWER_SAVE";
            case Msg::DRIVE_READ:            return "DRIVE_READ";
            case Msg::DRIVE_WRITE:           return "DRIVE_WRITE";
            case Msg::DRIVE_LED:             return "DRIVE_LED";
            case Msg::DRIVE_MOTOR:           return "DRIVE_MOTOR";
            case Msg::DRIVE_STEP:            return "DRIVE_STEP";
            case Msg::DISK_INSERT:           return "DISK_INSERT";
            case Msg::DISK_EJECT:            return "DISK_EJECT";
            case Msg::DISK_PROTECTED:        return "DISK_PROTECTED";
            case Msg::DISK_MODIFIED:         return "DISK_MODIFIED";
            case Msg::FILE_FLASHED:          return "FILE_FLASHED";

            case Msg::VC1530_CONNECT:        return "VC1530_CONNECT";
            case Msg::VC1530_TAPE:           return "VC1530_TAPE";
            case Msg::VC1530_PLAY:           return "VC1530_PLAY";
            case Msg::VC1530_MOTOR:          return "VC1530_MOTOR";
            case Msg::VC1530_COUNTER:        return "VC1530_COUNTER";

            case Msg::CRT_ATTACHED:          return "CRT_ATTACHED";

            case Msg::KB_PRESS:              return "KB_PRESS";
            case Msg::KB_RELEASE:            return "KB_RELEASE";
            case Msg::KB_LOCK:               return "KB_LOCK";
            case Msg::KB_UNLOCK:             return "KB_UNLOCK";

            case Msg::SHAKING:               return "SHAKING";

            case Msg::ROM_LOADED:            return "ROM_LOADED";
            case Msg::SNAPSHOT_RESTORED:     return "SNAPSHOT_RESTORED";
            case Msg::SNAPSHOT_SAVED:        return "SNAPSHOT_SAVED";

            case Msg::WORKSPACE_LOADED:      return "WORKSPACE_LOADED";
            case Msg::HIBERNATED:            return "HIBERNATED";
            case Msg::RVM_CHANGED:           return "RVM_CHANGED";
            case Msg::RVM_UPDATED:           return "RVM_UPDATED";
            case Msg::QUEUE_FULL:            return "QUEUE_FULL";
                
            case Msg::XRAY:             return "XRAY";

            case Msg::ALARM:                 return "ALARM";
            case Msg::RS232:                 return "RS232";
            case Msg::RS232_IN:              return "RS232_IN";
            case Msg::RS232_OUT:             return "RS232_OUT";

            case Msg::SRV_STATE:             return "SRV_STATE";
            case Msg::SRV_RECEIVE:           return "SRV_RECEIVE";
            case Msg::SRV_SEND:              return "SRV_SEND";
        }
        return "???";
    }
    
    static const char *help(Msg value)
    {
        return "";
    }
};

//
// Structures
//

/// Payload of CPU messages (the program counter)
typedef struct { u16 pc; } CpuMsg;
/* Reports a configuration request. The option is -1 if the request has changed
 * several options (e.g., a configuration scheme, in which case 'value' is the
 * scheme) or if it is not known which ones. The component id is -1 if the
 * request was not targeted at a single component.
 */
/// Payload of configuration messages
typedef struct { i32 option; i32 id; i64 value; } ConfigMsg;
/// Payload of drive messages
typedef struct { i16 nr; i16 value; i16 volume; i16 pan; } DriveMsg;
/// Payload of script messages
typedef struct { isize line; i16 delay; } ScriptMsg;

/// A message sent from the emulator to the GUI
typedef struct
{
    /// Type of the message
    Msg type;

    /// Message payload
    union {

        struct { i64 value; i64 value2; };///< Generic payload
        CpuMsg cpu;                      ///< CPU payload
        ConfigMsg config;                ///< Configuration payload
        DriveMsg drive;                  ///< Drive payload
        ScriptMsg script;                ///< Script payload
    };

    const char *str;                     ///< Optional text (may be null)
}
Message;

/// Stores a structured payload in a message (see MsgQueue::put)
inline void setPayload(Message &msg, const CpuMsg &payload) { msg.cpu = payload; }
inline void setPayload(Message &msg, const ConfigMsg &payload) { msg.config = payload; }
inline void setPayload(Message &msg, const DriveMsg &payload) { msg.drive = payload; }
inline void setPayload(Message &msg, const ScriptMsg &payload) { msg.script = payload; }


//
// Signatures
//

/* The callback receives the message and, for a message that reports a
 * failure, the exception that caused it (null otherwise). Both are only valid
 * for the duration of the call as far as pointers inside the message go; the
 * exception is a shared handle and can be kept.
 */
/// Signature of the function that receives messages
typedef void Callback(const void *, Message, std::exception_ptr);

}
