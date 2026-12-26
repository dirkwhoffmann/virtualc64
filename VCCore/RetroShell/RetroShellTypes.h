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

#include <exception>
#include <functional>

#include "BasicTypes.h"

namespace vc64 {

//
// Enumerations
//

/// Command sets of RetroShell
enum class CommandSet
{
    Commander,                           ///< Commands for controlling the emulator
    Debugger,                            ///< Commands for debugging the emulator
    Navigator                            ///< Commands for browsing CBM file systems
};

struct CommandSetEnum : utl::Reflectable<CommandSetEnum, CommandSet>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(CommandSet::Navigator);

    static const char *_key(CommandSet value)
    {
        switch (value) {

            case CommandSet::Commander:     return "COMMANDER";
            case CommandSet::Debugger:      return "DEBUGGER";
            case CommandSet::Navigator:     return "NAVIGATOR";
        }
        return "???";
    }
    static const char *help(CommandSet value)
    {
        return "";
    }
};

/// RetroShell special key
enum class RSKey
{
    UP,
    DOWN,
    LEFT,
    RIGHT,
    PAGE_UP,
    PAGE_DOWN,
    DEL,
    CUT,
    BACKSPACE,
    HOME,
    END,
    TAB,
    RETURN,
    CR
};

struct RSKeyEnum : utl::Reflectable<RSKeyEnum, RSKey>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(RSKey::CR);
    
    static const char *_key(RSKey value)
    {
        switch (value) {
                
            case RSKey::UP:          return "UP";
            case RSKey::DOWN:        return "DOWN";
            case RSKey::LEFT:        return "LEFT";
            case RSKey::RIGHT:       return "RIGHT";
            case RSKey::PAGE_UP:     return "PAGE_UP";
            case RSKey::PAGE_DOWN:   return "PAGE_DOWN";
            case RSKey::DEL:         return "DEL";
            case RSKey::CUT:         return "CUT";
            case RSKey::BACKSPACE:   return "BACKSPACE";
            case RSKey::HOME:        return "HOME";
            case RSKey::END:         return "END";
            case RSKey::TAB:         return "TAB";
            case RSKey::RETURN:      return "RETURN";
            case RSKey::CR:          return "CR";
        }
        return "???";
    }
    static const char *help(RSKey value)
    {
        return "";
    }
};

//
// Structures
//

/// A line of input for RetroShell
struct InputLine {

    /// Origin of an input line
    enum class Source {

        USER,                            ///< User-typed command
        SCRIPT,                          ///< Script command
        RPC,                             ///< JSON RPC request
        RSH,                             ///< RemoteShell request
        MCP                              ///< MCP tool call
    };

    /// Line number, RPC identifier, etc.
    isize id;

    /// Indicates where the command comes from
    Source type;

    /// The command to execute
    string input;

    /* Completion handler (may be empty).
     *
     * Called on the emulator thread once the command has been executed, with
     * the console output and a null exception pointer on success, or with the
     * exception on failure. A command that is dropped without being executed
     * (e.g., because a previous command of the same batch failed) is
     * completed with that failure. The handler runs while the shell is
     * locked, so it must be short and must not block.
     */
    /// Signature of the completion handler
    using Completion = std::function<void(const string &output, std::exception_ptr error)>;
    Completion completion;               ///< Optional completion handler

    /* Job identifier. Each call to asyncExec() or asyncExecScript() opens a
     * new job, and all lines of the call carry its identifier. RetroShell
     * reports the end of each job with Msg::RSH_DONE or Msg::RSH_ERROR. The
     * field is set by RetroShell; a value given by the caller is ignored.
     */
    isize job = 0;

    /* Delay in emulated frames. The line is executed once the emulator has
     * computed that many frames after the line has reached the front of the
     * queue. Until then, the line blocks the queue. A line with a delay and
     * an empty input is a pure delay, as created by 'wait'.
     */
    isize delay = 0;

    /// Returns true if the line was typed by the user
    bool isUserCommand() const { return type == Source::USER; }
    /// Returns true if the line stems from a script
    bool isScriptCommand() const { return type == Source::SCRIPT; }
    /// Returns true if the line is a JSON RPC request
    bool isRpcCommand() const { return type == Source::RPC; }
    /// Returns true if the line is a remote shell request
    bool isRshCommand() const { return type == Source::RSH; }
    /// Returns true if the line is an MCP tool call
    bool isMcpCommand() const { return type == Source::MCP; }
};

/// State of RetroShell
typedef struct
{
    /// Active console
    isize console;
    
    /// Relative position of the cursor
    isize cursorRel;
}
RetroShellInfo;

/// Vertical spacing, used in operator overloads
struct vspace { isize lines = 0; };

}
