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

#include "MemoryTypes.h"

namespace vc64 {

/* Counts memory accesses for the X-Ray visualizations. It keeps running
 * read / write counters per address. It is neither exposed through the API nor
 * snapshotted. Recording is off unless an X-Ray mode that needs it is active,
 * so the cost for everyone else is a single branch per access.
 */
class AccessTrace final {

public:

    // Running access counters per address (they wrap around, use differences)
    u32 reads[65536] = { };
    u32 writes[65536] = { };

    // Enables or disables recording
    bool enabled = false;

    void record(u16 addr, bool write)
    {
        (write ? writes : reads)[addr]++;
    }
};

}
