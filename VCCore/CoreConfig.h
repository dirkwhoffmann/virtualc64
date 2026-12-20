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

#pragma once

/* Configuration of the core framework (corelib). The framework is shared by all
 * emulators and compiled into the namespace of each emulator core.
 */
#define CORE_NAMESPACE  vc64
#define CORE_CONFIG     "vcconfig.h"
#define CORE_MACHINE    C64
#define CORE_PRODUCT    "VirtualC64"
#define CORE_HOMEPAGE   "dirkwhoffmann.github.io/virtualc64"
