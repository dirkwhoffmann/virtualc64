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

#include "C64Types.h"
#include "CPUTypes.h"
#include "CmdQueueTypes.h"
#include "Peddle.h"
#include <ostream>

namespace vc64 {

/* A beam trap pauses the emulator when the beam reaches a certain position,
 * given by a scanline (0 ... lines - 1) and a cycle (1 ... cycles per line).
 * The emulator pauses at the end of the cycle that has been observed.
 *
 * The next trap is announced with an event in slot SLOT_BTR. The event is
 * rescheduled at the start of each frame, after a reset, after loading a
 * snapshot, and whenever the list is modified.
 *
 * BeamTraps is deliberately not a CoreComponent: Every component adds to the
 * snapshot, and traps are a debugging aid which is not part of the machine.
 */
class BeamTraps final {

    class C64 &c64;

    // The list of traps. Each position is encoded in the address of a guard.
    peddle::Guards guards;

public:

    BeamTraps(C64 &ref);


    //
    // Managing traps
    //

    // Converts a beam position into the address of a guard and back
    static u32 encode(isize line, isize cycle) { return u32(line) << 16 | u32(cycle); }
    static isize lineOf(u32 addr) { return isize(addr >> 16); }
    static isize cycleOf(u32 addr) { return isize(addr & 0xFFFF); }

    // Returns the list of all traps
    const peddle::Guards &getGuards() const { return guards; }

    void set(u32 addr, isize ignores = 0);
    void move(isize nr, u32 newAddr);
    void remove(isize nr);
    void removeAll();
    void setEnable(isize nr, bool value);
    void toggle(isize nr) { setEnable(nr, guards.isDisabled(nr)); }

    // Processes a command of type GUARD_xxx
    void processCommand(const Command &cmd);

    // Prints the list of all traps
    void dump(std::ostream &os) const;

private:

    // Throws an exception if the argument is invalid
    void checkNr(isize nr) const;
    void checkAddr(u32 addr) const;

    // Called when the list has been modified
    void didChange();


    //
    // Processing events
    //

public:

    /* Schedules the event for the next trap. Traps that are reached in the
     * current cycle fire immediately. The argument is the number of cycles
     * until the current beam position is executed: 0 while the cycle is being
     * executed (event processing), 1 between two cycles.
     */
    void update(Cycle offset = 1);

    // Processes the event (called at the beginning of a cycle)
    void processEvent() { update(0); }
};

}
