// -----------------------------------------------------------------------------
// This file is part of corelib - The emulator core framework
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

#include "utl/abilities/Reflectable.h"

namespace corelib {

//
// Enumerations
//

/// Execution state
enum class ExecState : long
{
    OFF,          ///< Powered off
    PAUSED,       ///< Powered on, but currently paused
    RUNNING,      ///< Up and running
    HALTED        ///< Shut down
};

struct ExecStateEnum : utl::Reflectable<ExecStateEnum, ExecState>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(ExecState::HALTED);

    static const char *_key(ExecState value)
    {
        switch (value) {

            case ExecState::OFF:          return "OFF";
            case ExecState::PAUSED:       return "PAUSED";
            case ExecState::RUNNING:      return "RUNNING";
            case ExecState::HALTED:       return "HALTED";
        }
        return "???";
    }
    
    static const char *help(ExecState value)
    {
        return "";
    }
};

/// Error conditions detected by the framework
enum class Fault : long
{
    NOT_LAUNCHED,       ///< A state change was requested before the thread was launched
    SNAP_CORRUPTED      ///< The integrity check of a component failed
};

}
