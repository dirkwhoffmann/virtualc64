// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

/* This file adapts the shared Swift helpers (swiftlib) to VirtualC64. */

extension URL {

    // Name of the application's folder in Application Support
    static let appName = "VirtualC64"

    // File types that are extracted from gz archives
    static let unpackableTypes = ["VC64", "CRT", "D64", "T64", "PRG", "P00", "G64", "TAP"]

    // Suffixes of the media files (the same as in SiC64)
    static let diskSuffixes = ["d64", "g64", "t64", "prg", "p00"]
    static let programSuffixes = ["prg", "p00", "t64"]
    static let tapeSuffixes = ["tap"]
    static let cartridgeSuffixes = ["crt"]
}
