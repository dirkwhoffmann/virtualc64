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

#pragma once

#include "utl/abilities/Loggable.h"
#include <vector>

/* Logging and debug flags of the core framework. They work like the flags of
 * the emulators: constants in release builds, variables in debug builds. An
 * emulator can offer them to the user with the help of the descriptor tables.
 */

#ifdef NDEBUG
#define CONSTEXPR constexpr
#else
#define CONSTEXPR
#endif

namespace corelib {

using utl::LOG_OFF;
using utl::LOG_FATAL;
using utl::LOG_ERROR;
using utl::LOG_WARN;
using utl::LOG_INFO;
using utl::LOG_DEBUG;
using utl::LOG_TRACE;
using utl::FlagInfo;

#define CORE_LOG_FLAGS(E)                                                     \
                                                                              \
    E(LOG_RUN,          LOG_OFF,  "Run loop, component states")               \
    E(LOG_CMD,          LOG_OFF,  "Command queue")                            \
    E(LOG_MSG,          LOG_OFF,  "Message queue")                            \
    E(LOG_SNP,          LOG_OFF,  "Serialization (snapshots)")

#define CORE_DEBUG_FLAGS(E)                                                   \
                                                                              \
    E(SNP_VERIFY,       false, "Verify snapshot integrity")                   \
    E(SNAP_CORRUPTED,   false, "Force a snapshot corruption error")

#define DECLARE_LOG_FLAG(name, dflt, help) \
    inline CONSTEXPR long name = dflt;
CORE_LOG_FLAGS(DECLARE_LOG_FLAG)
#undef DECLARE_LOG_FLAG

#define DECLARE_DEBUG_FLAG(name, dflt, help) \
    inline CONSTEXPR bool name = dflt;
CORE_DEBUG_FLAGS(DECLARE_DEBUG_FLAG)
#undef DECLARE_DEBUG_FLAG

#ifndef NDEBUG

extern const std::vector<FlagInfo> logFlags;
extern const std::vector<FlagInfo> debugFlags;

#endif

}
