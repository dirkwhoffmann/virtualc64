// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------


extension MyController {
    
    var snapshotCount: Int { return mydocument.snapshots.count }
    
    func restoreLatestSnapshot() throws {
        
        if let latest = mydocument.snapshots.last {
            try mydocument.restoreSnapshot(latest)
        } else {
            NSSound.beep()
        }
    }
}
