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

#include "coredebug.h"

#ifndef NDEBUG

namespace corelib {

#define LOG_FLAG_ENTRY(name, dflt, help) \
    { #name, help, false, \
      []() -> utl::isize { return (utl::isize)name; }, \
      [](utl::isize value) { name = (long)value; } },

#define DEBUG_FLAG_ENTRY(name, dflt, help) \
    { #name, help, true, \
      []() -> utl::isize { return (utl::isize)name; }, \
      [](utl::isize value) { name = (bool)value; } },

const std::vector<FlagInfo> logFlags = { CORE_LOG_FLAGS(LOG_FLAG_ENTRY) };
const std::vector<FlagInfo> debugFlags = { CORE_DEBUG_FLAGS(DEBUG_FLAG_ENTRY) };

#undef LOG_FLAG_ENTRY
#undef DEBUG_FLAG_ENTRY

}

#endif
