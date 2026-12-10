// -----------------------------------------------------------------------------
// This file is part of Peddle - A MOS 65xx CPU emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

#pragma once

#include "PeddleTypes.h"

namespace PEDDLE_NAMESPACE {

/** @brief A single breakpoint or watchpoint
 *
 * A guard observes a single memory address.
 */
struct Guard {

    /// @brief The observed address
    u32 addr = 0;

    /// @brief Disabled guards never trigger
    bool enabled = true;

    /// @brief The number of hits that are skipped before the guard triggers
    isize ignore = 0;

public:

    /** @brief Checks if the guard hits
     *
     * A guard hits if it is enabled and observes the accessed address. If an
     * ignore counter is set, the hit is skipped and the counter is
     * decremented instead.
     *
     * @param addr  The accessed address
     * @return true if the guard triggers
     */
    bool eval(u32 addr);
};

}
