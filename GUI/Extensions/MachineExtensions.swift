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

    // File types that are extracted from zip and gz archives
    static let unpackableTypes = ["VC64", "CRT", "D64", "T64", "PRG", "P00", "G64", "TAP"]
}
