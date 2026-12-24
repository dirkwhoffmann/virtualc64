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

namespace corelib {

/* Category of a dump or debug output. The list covers the needs of all
 * emulators. The framework itself assigns no meaning to the entries.
 */
enum class Category : long
{
    BankMap,
    Beam,
    Beamtraps,
    Blocks,
    Breakpoints,
    Bus,
    Catchpoints,
    Checksums,
    Config,
    Current,
    Debug,
    Defaults,
    Disk,
    Dma,
    Drive,
    Events,
    FetchUnit,
    FileSystem,
    Geometry,
    Hunks,
    Info,
    Layout,
    List1,
    List2,
    Parameters,
    Partitions,
    Properties,
    Registers,
    RunAhead,
    Sections,
    Segments,
    Signals,
    Slots,
    State,
    Stats,
    Storage,
    Summary,
    SwTraps,
    Tod,
    Trace,
    Vectors,
    Volumes,
    Watchpoints
};

}
