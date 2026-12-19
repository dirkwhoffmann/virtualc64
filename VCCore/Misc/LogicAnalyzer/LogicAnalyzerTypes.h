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
#include "BusTypes.h"
#include "MemoryTypes.h"

namespace vc64 {

//
// Enumerations
//

/// Signals the logic analyzer can be connected to
enum class Probe : long
{
    NONE,       ///< Unconnected
    MEMORY,     ///< A memory cell or a register
    IRQ,        ///< Interrupt request (asserted = 1)
    NMI,        ///< Non-maskable interrupt (asserted = 1)
    RDY,        ///< Ready line of the CPU (running = 1)
    BA,         ///< Bus available (1 = the CPU may use the bus)
    AEC,        ///< Address enable control in phi2 (1 = the CPU has the bus)
    BADLINE,    ///< Bad line condition
    RW          ///< Direction of the CPU access in phi2 (read = 1)
};

struct ProbeEnum : utl::Reflectable<ProbeEnum, Probe> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Probe::RW);

    static const char *_key(Probe value)
    {
        switch (value) {

            case Probe::NONE:       return "NONE";
            case Probe::MEMORY:     return "MEMORY";
            case Probe::IRQ:        return "IRQ";
            case Probe::NMI:        return "NMI";
            case Probe::RDY:        return "RDY";
            case Probe::BA:         return "BA";
            case Probe::AEC:        return "AEC";
            case Probe::BADLINE:    return "BADLINE";
            case Probe::RW:         return "RW";
        }
        return "???";
    }

    static const char *help(Probe value)
    {
        switch (value) {

            case Probe::NONE:       return "Unconnected";
            case Probe::MEMORY:     return "Memory cell or register";
            case Probe::IRQ:        return "Interrupt request";
            case Probe::NMI:        return "Non-maskable interrupt";
            case Probe::RDY:        return "Ready line of the CPU";
            case Probe::BA:         return "Bus available";
            case Probe::AEC:        return "Address enable control";
            case Probe::BADLINE:    return "Bad line condition";
            case Probe::RW:         return "Read/write line of the CPU";
        }
        return "???";
    }

    // Number of bits the signal consists of
    static constexpr isize bits(Probe value)
    {
        switch (value) {

            case Probe::NONE:       return 0;
            case Probe::MEMORY:     return 8;

            default:
                return 1;
        }
    }
};

/// Device that has accessed the bus in a clock phase
enum class BusOwner : u8
{
    NONE,       ///< Nobody (the bus floats)
    CPU,        ///< The CPU
    VICII       ///< The video chip
};

constexpr isize LA_CHANNEL_COUNT = 4;

/// Control lines recorded in each cycle (see LogicAnalyzerSample::lines)
namespace LA {

constexpr u8 IRQ        = 1 << 0;   ///< IRQ line asserted
constexpr u8 NMI        = 1 << 1;   ///< NMI line asserted
constexpr u8 RDY        = 1 << 2;   ///< RDY line high
constexpr u8 BA         = 1 << 3;   ///< BA line high
constexpr u8 BADLINE    = 1 << 4;   ///< Bad line condition
}


//
// Structures
//

/** State of the machine in a CPU cycle
 *
 *  A cycle consists of two clock phases. In the first one (phi1), VICII
 *  accesses the bus. In the second one (phi2), the bus belongs to the CPU,
 *  unless VICII has pulled down BA for at least three cycles.
 */
struct LogicAnalyzerSample
{
    i64 frame = 0;                          ///< Frame
    isize vpos = 0;                         ///< Scanline
    isize hpos = 0;                         ///< Cycle in the scanline (first cycle = 1)
    i64 cycle = 0;                          ///< CPU cycle

    u16 addrPhi1 = 0;                       ///< Address bus in phi1
    u8 dataPhi1 = 0xFF;                     ///< Data bus in phi1
    BusOwner ownerPhi1 = BusOwner::NONE;    ///< Device that has accessed the bus in phi1
    MemAccess accessPhi1 = MemAccess::I;    ///< Type of the VICII access in phi1
    MemType typePhi1 = MemType::NONE;       ///< Memory seen by the access in phi1

    u16 addrPhi2 = 0;                       ///< Address bus in phi2
    u8 dataPhi2 = 0xFF;                     ///< Data bus in phi2
    BusOwner owner = BusOwner::NONE;        ///< Device that has accessed the bus in phi2
    MemAccess accessPhi2 = MemAccess::C;    ///< Type of the VICII access in phi2
    MemType typePhi2 = MemType::NONE;       ///< Memory seen by the access in phi2
    bool read = true;                       ///< Direction of the CPU access in phi2

    u8 lines = 0;                           ///< Control lines (see namespace LA)
    i16 values[LA_CHANNEL_COUNT] = { };     ///< Values of the probes (-1 = unknown)
};

/// Configuration of the logic analyzer
typedef struct
{
    bool connect;                           ///< Enable switch
    Probe channel[LA_CHANNEL_COUNT];        ///< Probes
    u16 addr[LA_CHANNEL_COUNT];             ///< Probed addresses (Probe::MEMORY)
}
LogicAnalyzerConfig;

}
