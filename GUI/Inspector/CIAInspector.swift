// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class CIAInspector: Inspector {

    // Outlets
    @IBOutlet weak var ciaSelector: NSSegmentedControl!
    @IBOutlet weak var ciaPRA: NSTextField!
    @IBOutlet weak var ciaPRAbinary: NSTextField!
    @IBOutlet weak var ciaDDRA: NSTextField!
    @IBOutlet weak var ciaDDRAbinary: NSTextField!
    @IBOutlet weak var ciaPA7: NSButton!
    @IBOutlet weak var ciaPA6: NSButton!
    @IBOutlet weak var ciaPA5: NSButton!
    @IBOutlet weak var ciaPA4: NSButton!
    @IBOutlet weak var ciaPA3: NSButton!
    @IBOutlet weak var ciaPA2: NSButton!
    @IBOutlet weak var ciaPA1: NSButton!
    @IBOutlet weak var ciaPA0: NSButton!
    @IBOutlet weak var ciaPRB: NSTextField!
    @IBOutlet weak var ciaPRBbinary: NSTextField!
    @IBOutlet weak var ciaDDRB: NSTextField!
    @IBOutlet weak var ciaDDRBbinary: NSTextField!
    @IBOutlet weak var ciaPB7: NSButton!
    @IBOutlet weak var ciaPB6: NSButton!
    @IBOutlet weak var ciaPB5: NSButton!
    @IBOutlet weak var ciaPB4: NSButton!
    @IBOutlet weak var ciaPB3: NSButton!
    @IBOutlet weak var ciaPB2: NSButton!
    @IBOutlet weak var ciaPB1: NSButton!
    @IBOutlet weak var ciaPB0: NSButton!
    @IBOutlet weak var ciaTA: NSTextField!
    @IBOutlet weak var ciaTAlatch: NSTextField!
    @IBOutlet weak var ciaTArunning: NSButton!
    @IBOutlet weak var ciaTAtoggle: NSButton!
    @IBOutlet weak var ciaTApbout: NSButton!
    @IBOutlet weak var ciaTAoneShot: NSButton!
    @IBOutlet weak var ciaTB: NSTextField!
    @IBOutlet weak var ciaTBlatch: NSTextField!
    @IBOutlet weak var ciaTBrunning: NSButton!
    @IBOutlet weak var ciaTBtoggle: NSButton!
    @IBOutlet weak var ciaTBpbout: NSButton!
    @IBOutlet weak var ciaTBoneShot: NSButton!
    @IBOutlet weak var ciaICR: NSTextField!
    @IBOutlet weak var ciaICRbinary: NSTextField!
    @IBOutlet weak var ciaIMR: NSTextField!
    @IBOutlet weak var ciaIMRbinary: NSTextField!
    @IBOutlet weak var ciaIntLineLow: NSButton!
    @IBOutlet weak var ciaTodHours: NSTextField!
    @IBOutlet weak var ciaTodMinutes: NSTextField!
    @IBOutlet weak var ciaTodSeconds: NSTextField!
    @IBOutlet weak var ciaTodTenth: NSTextField!
    @IBOutlet weak var ciaAlarmHours: NSTextField!
    @IBOutlet weak var ciaAlarmMinutes: NSTextField!
    @IBOutlet weak var ciaAlarmSeconds: NSTextField!
    @IBOutlet weak var ciaTodIntEnable: NSButton!
    @IBOutlet weak var ciaAlarmTenth: NSTextField!
    @IBOutlet weak var ciaSDR: NSTextField!
    @IBOutlet weak var ciaSSR: NSTextField!
    @IBOutlet weak var ciaSSRbinary: NSTextField!
    @IBOutlet weak var ciaIdleCycles: NSTextField!
    @IBOutlet weak var ciaIdleLevelText: NSTextField!
    @IBOutlet weak var ciaIdleLevel: NSLevelIndicator!

    // Cached state
    var ciaInfo: vc64.CIAInfo!
    var ciaStats: vc64.CIAMetrics!

    override var displayedPanel: Panel { return .cia }

    override func refreshPanel(count: Int, full: Bool) {

        refreshCIA(count: count, full: full)
    }
    
    private var selectedCia: Int { return ciaSelector.indexOfSelectedItem }
    private var cia1: Bool { return selectedCia == 0 }
    
    private func cacheCIA() {

        if let emu = emu {

            let cia = cia1 ? emu.cia1! : emu.cia2!

            ciaInfo = emu.paused ? cia.info : cia.cachedInfo
            ciaStats = cia.stats
        }
    }

    func refreshCIA(count: Int = 0, full: Bool = false) {

        cacheCIA()

        if full {
            
            ciaPA0.title = (cia1 ? "C0,JB0"    : "VA14")
            ciaPA1.title = (cia1 ? "C1,JB1"    : "VA15")
            ciaPA2.title = (cia1 ? "C2,JB2"    : "User M")
            ciaPA3.title = (cia1 ? "C3,JB4"    : "ATN")
            ciaPA4.title = (cia1 ? "C4,BTNB"   : "CLK")
            ciaPA5.title = (cia1 ? "C5"        : "DATA")
            ciaPA6.title = (cia1 ? "C6"        : "CLK")
            ciaPA7.title = (cia1 ? "C7"        : "DATA")

            ciaPB0.title = (cia1 ? "R0, JOYA0" : "User C")
            ciaPB1.title = (cia1 ? "R1, JOYA1" : "User D")
            ciaPB2.title = (cia1 ? "R2, JOYA2" : "User E")
            ciaPB3.title = (cia1 ? "R3, JOYA3" : "User F")
            ciaPB4.title = (cia1 ? "R4, BTNA"  : "User H")
            ciaPB5.title = (cia1 ? "R5"        : "User J")
            ciaPB6.title = (cia1 ? "R6"        : "User K")
            ciaPB7.title = (cia1 ? "R7"        : "User L")

            ciaPRAbinary.assignFormatter(fmt8b, alignment: .right)
            ciaDDRAbinary.assignFormatter(fmt8b, alignment: .right)
            ciaPRBbinary.assignFormatter(fmt8b, alignment: .right)
            ciaDDRBbinary.assignFormatter(fmt8b, alignment: .right)
            ciaICRbinary.assignFormatter(fmt8b, alignment: .right)
            ciaIMRbinary.assignFormatter(fmt8b, alignment: .right)
            ciaPRA.assignFormatter(fmt8, alignment: .right)
            ciaDDRA.assignFormatter(fmt8, alignment: .right)
            ciaPRB.assignFormatter(fmt8, alignment: .right)
            ciaDDRB.assignFormatter(fmt8, alignment: .right)
            ciaTodHours.assignFormatter(fmt8, alignment: .right)
            ciaTodMinutes.assignFormatter(fmt8, alignment: .right)
            ciaTodSeconds.assignFormatter(fmt8, alignment: .right)
            ciaTodTenth.assignFormatter(fmt8, alignment: .right)
            ciaAlarmHours.assignFormatter(fmt8, alignment: .right)
            ciaAlarmMinutes.assignFormatter(fmt8, alignment: .right)
            ciaAlarmSeconds.assignFormatter(fmt8, alignment: .right)
            ciaAlarmTenth.assignFormatter(fmt8, alignment: .right)
            ciaIMR.assignFormatter(fmt8, alignment: .right)
            ciaICR.assignFormatter(fmt8, alignment: .right)
            ciaICR.assignFormatter(fmt8, alignment: .right)
            ciaSDR.assignFormatter(fmt8, alignment: .right)
            ciaSSR.assignFormatter(fmt8, alignment: .right)
            ciaSSRbinary.assignFormatter(fmt8b, alignment: .right)
            ciaTA.assignFormatter(fmt16, alignment: .right)
            ciaTAlatch.assignFormatter(fmt16, alignment: .right)
            ciaTB.assignFormatter(fmt16, alignment: .right)
            ciaTBlatch.assignFormatter(fmt16, alignment: .right)
            
            ciaIntLineLow.title = (cia1 ? "IRQ" : "NMI") + " line grounded"
        }

        ciaTA.intValue = Int32(ciaInfo.timerA.count)
        ciaTAlatch.intValue = Int32(ciaInfo.timerA.latch)
        ciaTArunning.state = ciaInfo.timerA.running ? .on : .off
        ciaTAtoggle.state = ciaInfo.timerA.toggle ? .on : .off
        ciaTApbout.state = ciaInfo.timerA.pbout ? .on : .off
        ciaTAoneShot.state = ciaInfo.timerA.oneShot ? .on : .off

        ciaTB.intValue = Int32(ciaInfo.timerB.count)
        ciaTBlatch.intValue = Int32(ciaInfo.timerB.latch)
        ciaTBrunning.state = ciaInfo.timerB.running ? .on : .off
        ciaTBtoggle.state = ciaInfo.timerB.toggle ? .on : .off
        ciaTBpbout.state = ciaInfo.timerB.pbout ? .on : .off
        ciaTBoneShot.state = ciaInfo.timerB.oneShot ? .on : .off

        ciaPRA.intValue = Int32(ciaInfo.portA.reg)
        ciaPRAbinary.intValue = Int32(ciaInfo.portA.reg)
        ciaDDRA.intValue = Int32(ciaInfo.portA.dir)
        ciaDDRAbinary.intValue = Int32(ciaInfo.portA.dir)

        var bits = ciaInfo.portA.port
        ciaPA7.state = (bits & 0b10000000) != 0 ? .on : .off
        ciaPA6.state = (bits & 0b01000000) != 0 ? .on : .off
        ciaPA5.state = (bits & 0b00100000) != 0 ? .on : .off
        ciaPA4.state = (bits & 0b00010000) != 0 ? .on : .off
        ciaPA3.state = (bits & 0b00001000) != 0 ? .on : .off
        ciaPA2.state = (bits & 0b00000100) != 0 ? .on : .off
        ciaPA1.state = (bits & 0b00000010) != 0 ? .on : .off
        ciaPA0.state = (bits & 0b00000001) != 0 ? .on : .off

        ciaPRB.intValue = Int32(ciaInfo.portB.reg)
        ciaPRBbinary.intValue = Int32(ciaInfo.portB.reg)
        ciaPRB.intValue = Int32(ciaInfo.portB.reg)
        ciaDDRB.intValue = Int32(ciaInfo.portB.dir)

        bits = ciaInfo.portB.port
        ciaPB7.state = (bits & 0b10000000) != 0 ? .on : .off
        ciaPB6.state = (bits & 0b01000000) != 0 ? .on : .off
        ciaPB5.state = (bits & 0b00100000) != 0 ? .on : .off
        ciaPB4.state = (bits & 0b00010000) != 0 ? .on : .off
        ciaPB3.state = (bits & 0b00001000) != 0 ? .on : .off
        ciaPB2.state = (bits & 0b00000100) != 0 ? .on : .off
        ciaPB1.state = (bits & 0b00000010) != 0 ? .on : .off
        ciaPB0.state = (bits & 0b00000001) != 0 ? .on : .off

        ciaICR.intValue = Int32(ciaInfo.icr)
        ciaICRbinary.intValue = Int32(ciaInfo.icr)
        ciaIMR.intValue = Int32(ciaInfo.imr)
        ciaIMRbinary.intValue = Int32(ciaInfo.imr)
        ciaIntLineLow.state = ciaInfo.intLine ? .off : .on
        
        ciaTodHours.intValue = Int32(ciaInfo.tod.time.hour)
        ciaTodMinutes.intValue = Int32(ciaInfo.tod.time.min)
        ciaTodSeconds.intValue = Int32(ciaInfo.tod.time.sec)
        ciaTodTenth.intValue = Int32(ciaInfo.tod.time.tenth)
        ciaAlarmHours.intValue = Int32(ciaInfo.tod.alarm.hour)
        ciaAlarmMinutes.intValue = Int32(ciaInfo.tod.alarm.min)
        ciaAlarmSeconds.intValue = Int32(ciaInfo.tod.alarm.sec)
        ciaAlarmTenth.intValue = Int32(ciaInfo.tod.alarm.tenth)
        ciaTodIntEnable.state = ciaInfo.todIntEnable ? .on : .off

        ciaSDR.intValue = Int32(ciaInfo.sdr)
        ciaSSR.intValue = Int32(ciaInfo.ssr)

        let idlePercentage = Int(ciaStats.idlePercentage * 100)
        ciaIdleCycles.stringValue = "\(ciaStats.idleSince) cycles"
        ciaIdleLevel.integerValue = idlePercentage
        ciaIdleLevelText.stringValue = "\(idlePercentage) %"
    }

    @IBAction func selectCIAAction(_ sender: Any!) {

        fullRefresh()
    }
}
