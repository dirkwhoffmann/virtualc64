// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Carts/CartTypes.h"
#include <span>

namespace retro::vault {

/* Finds out what type of cartridge an Atari 2600 image belongs to
 *
 * The image doesn't tell, as it contains nothing but the Rom. Two things give
 * the type away: The size, and the way the program switches banks. Each type
 * reacts to other addresses ("hotspots"), so the detector counts the
 * instructions that access them.
 */
class CartDetector {

    std::span<const u8> image;

public:

    explicit CartDetector(std::span<const u8> image) : image(image) { }

    // Analyzes the image. Returns UNKNOWN if the type can't be determined
    CartType detect() const;

    /* Returns the type given by a file name extension, which is the key of the
     * type (".f8sc") or its three-letter form (".f8s"). Returns UNKNOWN for
     * all other extensions, including the common ones (".a26", ".bin").
     */
    static CartType typeOf(const fs::path &path);

private:

    /* Returns the size the image is supposed to have, in KB. Some dumps lack a
     * few bytes or have a few too many. Returns 0 for all other odd sizes.
     */
    isize nominalSize() const;

    /* Counts the instructions with an absolute address between 'first' and
     * 'last'. Addresses are compared as the cartridge port sees them, i.e.,
     * the upper three bits are ignored.
     */
    isize countAccesses(u16 first, u16 last) const;

    // Counts the instructions that store a register in a zero page address
    isize countZeroPageStores(u8 addr) const;

    // Counts the subroutine calls to a 4 KB page (0xD, 0xF, etc.) within a bank
    isize countCalls(isize bank, u8 page) const;

    // Counts how often the image contains a certain text
    isize countText(string_view text) const;

    /* Checks for a Super Chip. Its 128 bytes of RAM hide the first 256 bytes of
     * each bank, which is why they are unused in the image. Depending on how
     * the cartridge was dumped, the image contains a fill pattern or the RAM,
     * which shows up twice in this case.
     */
    bool hasSuperChip() const;
};

}
