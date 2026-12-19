// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class LogicViewFormatter {

    var hex = false
    var padding = false

    // Zero padding follows the format setting of the inspector
    func string(from value: Int, bitWidth: Int) -> String {

        if !padding { return hex ? String(format: "%X", value) : String(value) }

        let digits = hex ? (bitWidth + 3) / 4 : String((1 << bitWidth) - 1).count

        return hex ? String(format: "%0\(digits)X", value)
                   : String(format: "%0\(digits)u", value)
    }
}
