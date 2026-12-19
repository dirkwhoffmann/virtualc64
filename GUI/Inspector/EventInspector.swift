// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class EventInspector: Inspector {

    // Outlets
    @IBOutlet weak var evCpuProgress: NSTextField!
    @IBOutlet weak var evVicProgress: NSTextField!
    @IBOutlet weak var evCia1Progress: NSTextField!
    @IBOutlet weak var evCia2Progress: NSTextField!
    @IBOutlet weak var evTableView: EventTableView!

    // Cached state
    var eventInfo: vc64.C64Info!

    override var displayedPanel: Panel { return .events }

    override func refreshPanel(count: Int, full: Bool) {

        refreshEvents(count: count, full: full)
    }

    private func cacheEvents() {

        if let emu = emu {
            eventInfo = emu.paused ? emu.c64.info : emu.c64.cachedInfo
        }
    }

    func refreshEvents(count: Int = 0, full: Bool = false) {

        cacheEvents()

        evCpuProgress.stringValue = "\(eventInfo.cpuProgress) Cycles"
        evVicProgress.stringValue = "\(eventInfo.frame) Frames"
        evCia1Progress.stringValue = "\(eventInfo.cia1Progress) Cycles"
        evCia2Progress.stringValue = "\(eventInfo.cia2Progress) Cycles"

        evTableView.refresh(count: count, full: full)
    }
}
