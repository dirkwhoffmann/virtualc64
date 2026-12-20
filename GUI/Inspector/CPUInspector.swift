// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

// Interrupt sources (vc64::INTSRC_*). C++ constants are not visible to Swift.
private let INTSRC_CIA = 0b00000001
private let INTSRC_VIC = 0b00000010
private let INTSRC_EXP = 0b00010000
private let INTSRC_KBD = 0b00100000

class CPUInspector: Inspector {

    // Outlets
    @IBOutlet weak var cpuInstrView: InstrTableView!
    @IBOutlet weak var cpuTraceView: TraceTableView!
    @IBOutlet weak var cpuBreakView: BreakTableView!
    @IBOutlet weak var cpuWatchView: WatchTableView!
    @IBOutlet weak var cpuPc: NSTextField!
    @IBOutlet weak var cpuPcWarning: NSTextField!
    @IBOutlet weak var cpuSp: NSTextField!
    @IBOutlet weak var cpuA: NSTextField!
    @IBOutlet weak var cpuX: NSTextField!
    @IBOutlet weak var cpuY: NSTextField!
    @IBOutlet weak var cpuN: NSButton!
    @IBOutlet weak var cpuZ: NSButton!
    @IBOutlet weak var cpuC: NSButton!
    @IBOutlet weak var cpuI: NSButton!
    @IBOutlet weak var cpuB: NSButton!
    @IBOutlet weak var cpuD: NSButton!
    @IBOutlet weak var cpuV: NSButton!
    @IBOutlet weak var cpuPortReg: NSTextField!
    @IBOutlet weak var cpuPortDir: NSTextField!
    @IBOutlet weak var cpuIrq: NSButton!
    @IBOutlet weak var cpuIrqCIA: NSButton!
    @IBOutlet weak var cpuIrqVIC: NSButton!
    @IBOutlet weak var cpuIrqEXP: NSButton!
    @IBOutlet weak var cpuNmi: NSButton!
    @IBOutlet weak var cpuNmiCIA: NSButton!
    @IBOutlet weak var cpuNmiKBD: NSButton!
    @IBOutlet weak var cpuNmiEXP: NSButton!
    @IBOutlet weak var cpuRdy: NSButton!

    // Cached state
    var cpuInfo: vc64.CPUInfo!

    override var displayedPanel: Panel { return .cpu }

    override func refreshPanel(count: Int, full: Bool) {

        refreshCPU(count: count, full: full)
    }
    
    private func cacheCPU() {

        if let emu = emu {

            cpuInfo = emu.paused ? emu.cpu.info : emu.cpu.cachedInfo
        }
    }

    func refreshCPU(count: Int = 0, full: Bool = false) {
        
        if let emu = emu {

            cacheCPU()

            if full {

                // if hex { emu.cpu.setHex() } else { emu.cpu.setDec() }
                cpuPc.assignFormatter(fmt16, alignment: .right)
                cpuSp.assignFormatter(fmt8, alignment: .right)
                cpuA.assignFormatter(fmt8, alignment: .right)
                cpuX.assignFormatter(fmt8, alignment: .right)
                cpuY.assignFormatter(fmt8, alignment: .right)
                cpuPortReg.assignFormatter(fmt8, alignment: .right)
                cpuPortDir.assignFormatter(fmt8, alignment: .right)
            }

            cpuPcWarning.isHidden = cpuInfo.next == 0 || emu.running
            cpuPc.integerValue = Int(cpuInfo.pc)
            cpuSp.integerValue = Int(cpuInfo.sp)
            cpuA.integerValue = Int(cpuInfo.a)
            cpuX.integerValue = Int(cpuInfo.x)
            cpuY.integerValue = Int(cpuInfo.y)

            cpuN.state = (cpuInfo.sr & 0x80) != 0 ? .on : .off
            cpuV.state = (cpuInfo.sr & 0x40) != 0 ? .on : .off
            cpuB.state = (cpuInfo.sr & 0x10) != 0 ? .on : .off
            cpuD.state = (cpuInfo.sr & 0x08) != 0 ? .on : .off
            cpuI.state = (cpuInfo.sr & 0x04) != 0 ? .on : .off
            cpuZ.state = (cpuInfo.sr & 0x02) != 0 ? .on : .off
            cpuC.state = (cpuInfo.sr & 0x01) != 0 ? .on : .off

            cpuIrq.state = (cpuInfo.irq != 0) ? .on : .off
            cpuIrqCIA.state = (cpuInfo.irq & UInt8(INTSRC_CIA)) != 0 ? .on : .off
            cpuIrqVIC.state = (cpuInfo.irq & UInt8(INTSRC_VIC)) != 0 ? .on : .off
            cpuIrqEXP.state = (cpuInfo.irq & UInt8(INTSRC_EXP)) != 0 ? .on : .off
            cpuNmi.state = (cpuInfo.nmi != 0) ? .on : .off
            cpuNmiCIA.state = (cpuInfo.nmi & UInt8(INTSRC_CIA)) != 0 ? .on : .off
            cpuNmiKBD.state = (cpuInfo.nmi & UInt8(INTSRC_KBD)) != 0 ? .on : .off
            cpuNmiEXP.state = (cpuInfo.nmi & UInt8(INTSRC_EXP)) != 0 ? .on : .off
            cpuRdy.state = cpuInfo.rdy ? .on : .off

            cpuPortReg.integerValue = Int(cpuInfo.processorPort)
            cpuPortDir.integerValue = Int(cpuInfo.processorPortDir)

            cpuInstrView.refresh(count: count, full: full, addr: Int(cpuInfo.pc0))
            cpuTraceView.refresh(count: count, full: full)
            cpuBreakView.refresh(count: count, full: full)
            cpuWatchView.refresh(count: count, full: full)
        }
    }
    
    override func process(messsage msg: Message) {

        var pc: Int { return Int(msg.cpu.pc) }

        switch msg.type {

        case .RUN, .STEP, .RESET, .BREAKPOINT_REACHED:

            cpuInstrView.alertAddr = nil

        case .WATCHPOINT_REACHED:

            cpuInstrView.alertAddr = pc

        default:
            break
        }

        super.process(messsage: msg)

        switch msg.type {

        case .STEP, .CPU_JUMPED:

            scrollToPC()

        case .BREAKPOINT_REACHED, .WATCHPOINT_REACHED:

            scrollToPC(pc: pc)

        default:
            break
        }
    }

    func scrollToPC() {

        if cpuInfo != nil {
            scrollToPC(pc: Int(cpuInfo.pc0))
        }
    }

    func scrollToPC(pc: Int) {

        cpuInstrView.jumpTo(addr: pc)
    }

    @IBAction func cpuClearTraceBufferAction(_ sender: NSButton!) {

        emu?.cpu.clearLog()
        refreshCPU(full: true)
    }
    
    @IBAction func cpuGotoAction(_ sender: NSSearchField!) {

        if sender.stringValue == "" {
            cpuInstrView.jumpTo(addr: Int(cpuInfo.pc0))
        } else if let addr = Int(sender.stringValue, radix: 16) {
            cpuInstrView.jumpTo(addr: addr)
        } else {
            sender.stringValue = ""
        }
    }
}
