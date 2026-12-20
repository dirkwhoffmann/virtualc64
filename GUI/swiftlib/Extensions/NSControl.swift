// -----------------------------------------------------------------------------
// This file is part of swiftlib (Swift Helper Library)
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

extension NSControl {
    
    func assignFormatter(_ formatter: Formatter, alignment: NSTextAlignment? = nil) {
        
        abortEditing()
        self.formatter = formatter
        if let alignment = alignment { self.alignment = alignment }
        needsDisplay = true
    }
}
