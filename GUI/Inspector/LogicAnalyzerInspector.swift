// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class LogicAnalyzerInspector: Inspector {

    // Outlets
    @IBOutlet weak var busScrollView: NSScrollView!
    @IBOutlet weak var busLogicView: LogicView!
    @IBOutlet weak var busZoomSlider: NSSlider!
    @IBOutlet weak var busProbe0: NSComboButton!
    @IBOutlet weak var busProbe1: NSComboButton!
    @IBOutlet weak var busProbe2: NSComboButton!
    @IBOutlet weak var busProbe3: NSComboButton!

    @IBOutlet weak var laEnable: NSButton!
    @IBOutlet weak var laInfo: NSTextField!
    @IBOutlet weak var laBeamTrap: NSButton!
    @IBOutlet weak var laLine: NSTextField!
    @IBOutlet weak var laCycle: NSTextField!
    @IBOutlet weak var busSymbolic: NSButton!

    var probes: [NSComboButton] { [busProbe0, busProbe1, busProbe2, busProbe3] }

    override var displayedPanel: Panel { return .logicAnalyzer }

    var zoom: Double {
        get { busZoomSlider.doubleValue }
        set {
            busZoomSlider.doubleValue = newValue

            // The slider clamps the value to its range
            let w = busScrollView.frame.size.width * CGFloat(busZoomSlider.doubleValue)
            let h = busScrollView.frame.size.height
            busLogicView.setFrameSize(NSSize(width: w, height: h))
        }
    }

    static let presets: [(String?, Probe, Int?)] = [

        ("None",                .NONE,      nil),
        (nil,                   .NONE,      nil),
        ("IRQ",                 .IRQ,       nil),
        ("NMI",                 .NMI,       nil),
        ("RDY",                 .RDY,       nil),
        ("BA",                  .BA,        nil),
        ("AEC",                 .AEC,       nil),
        ("Bad Line",            .BADLINE,   nil),
        ("R/W",                 .RW,        nil),
        (nil,                   .NONE,      nil),
        ("VIC Control 1",       .MEMORY,    0xD011),
        ("VIC Raster",          .MEMORY,    0xD012),
        ("VIC Control 2",       .MEMORY,    0xD016),
        ("VIC Memory Setup",    .MEMORY,    0xD018),
        ("VIC IRQ Flags",       .MEMORY,    0xD019),
        ("VIC IRQ Mask",        .MEMORY,    0xD01A),
        ("VIC Border Color",    .MEMORY,    0xD020),
        ("VIC Background",      .MEMORY,    0xD021),
        (nil,                   .NONE,      nil),
        ("SID Oscillator 3",    .MEMORY,    0xD41B),
        ("SID Envelope 3",      .MEMORY,    0xD41C),
        (nil,                   .NONE,      nil),
        ("CIA1 Port A",         .MEMORY,    0xDC00),
        ("CIA1 Port B",         .MEMORY,    0xDC01),
        ("CIA1 Timer A Lo",     .MEMORY,    0xDC04),
        ("CIA1 Timer A Hi",     .MEMORY,    0xDC05),
        ("CIA2 Port A",         .MEMORY,    0xDD00),
        ("CIA2 Port B",         .MEMORY,    0xDD01),
        (nil,                   .NONE,      nil),
        ("Processor Port",      .MEMORY,    0x0001),
        (nil,                   .NONE,      nil)
    ]

    func probeOption(_ channel: Int) -> Opt { Opt(rawValue: Opt.LA_PROBE0.rawValue + channel)! }
    func addrOption(_ channel: Int) -> Opt { Opt(rawValue: Opt.LA_ADDR0.rawValue + channel)! }

    // Records samples as long as an analyzer window is open
    override func dialogDidShow() {

        emu?.setAsync(.LA_CONNECT, enable: true)
        super.dialogDidShow()
    }

    override func panelWillClose() {

        if !parent.inspectors.contains(where: { $0 is LogicAnalyzerInspector }) {
            emu?.setAsync(.LA_CONNECT, enable: false)
        }
    }

    override func refreshPanel(count: Int, full: Bool) {

        refreshAnalyzer(count: count, full: full)
    }

    override func process(messsage msg: Message) {

        super.process(messsage: msg)
        if msg.type == .PAUSE { scrollToLatest() }

        // Traps may be modified in RetroShell
        if msg.type == .GUARD_UPDATED { fullRefresh() }
    }

    func initProbeSelector(_ channel: Int, _ popup: NSComboButton) {

        let menu = NSMenu()

        // Add presets
        for (index, preset) in LogicAnalyzerInspector.presets.enumerated() {

            if let name = preset.0 {
                let item = NSMenuItem(title: name, action: #selector(busProbeAction(_ :)), keyEquivalent: "")
                item.tag = 128 * channel + index
                menu.addItem(item)
            } else {
                menu.addItem(NSMenuItem.separator())
            }
        }

        // Create a custom view with an embedded text field
        let view = NSView(frame: NSRect(x: 0, y: 0, width: 128+12+12, height: 24+4+4))
        let text = NSTextField(frame: NSRect(x: 12, y: 4, width: 128, height: 24))
        text.placeholderString = "Enter address"
        text.refusesFirstResponder = true
        text.action = #selector(busAddrAction(_ :))
        text.target = self
        text.tag = channel
        view.addSubview(text)

        // Add the address field
        let menuItem = NSMenuItem()
        menuItem.view = view
        menu.addItem(menuItem)

        popup.menu = menu
    }

    func refreshProbeSelector(_ channel: Int, _ popup: NSComboButton) {

        guard let emu = emu, let probe = Probe(rawValue: emu.get(probeOption(channel))) else { return }
        let addr = emu.get(addrOption(channel))

        switch probe {

        case .NONE:

            popup.title = "Connect..."

        case .MEMORY:

            // Show the name of the preset if there is one
            let preset = LogicAnalyzerInspector.presets.first { $0.1 == .MEMORY && $0.2 == addr }
            popup.title = preset?.0 ?? String(format: "%04X", addr)

        default:

            popup.title = LogicAnalyzerInspector.presets.first { $0.1 == probe }?.0 ?? "???"
        }
    }

    func refreshAnalyzer(count: Int = 0, full: Bool = false) {

        if full {

            laInfo.font = NSFont.monospacedSystemFont(ofSize: 12, weight: .regular)

            for (channel, popup) in probes.enumerated() {

                if popup.menu.items.isEmpty { initProbeSelector(channel, popup) }
                refreshProbeSelector(channel, popup)
            }
        }

        laEnable.state = emu?.get(.LA_CONNECT) != 0 ? .on : .off
        if full || count % 2 == 0 { busLogicView.cacheData(); busLogicView.update() }
        if full { refreshBeamtrap() }
        updateInfo()
    }

    // Shows the first beam trap in the "Break at" fields
    func refreshBeamtrap() {

        guard let la = emu?.logicAnalyzer else { return }

        let enabled = la.beamtrapEnabled
        laBeamTrap.state = enabled ? .on : .off
        laLine.isEnabled = enabled
        laCycle.isEnabled = enabled

        // Keep the default values until a trap exists, and don't disturb typing
        if la.hasBeamtrap {

            let addr = la.beamtrapAddr
            if laLine.currentEditor() == nil { laLine.integerValue = addr >> 16 }
            if laCycle.currentEditor() == nil { laCycle.integerValue = addr & 0xFFFF }
        }
    }

    // The position entered in the "Break at" fields
    private var beamtrapAddr: Int {

        let line = max(0, min(laLine.integerValue, 0xFFFF))
        let cycle = max(0, min(laCycle.integerValue, 0xFFFF))
        return line << 16 | cycle
    }

    // Shows the sample below the mouse pointer in the bottom row
    func updateInfo() {

        let text = busLogicView.hoverText()
        if laInfo.stringValue != text { laInfo.stringValue = text }
    }

    func scrollToLatest() {

        // The most recent sample is always displayed in the rightmost segment
        let newx = max(busLogicView.bounds.width - busScrollView.bounds.width, 0)
        NSAnimationContext.runAnimationGroup({ context in
            context.duration = 0.5
            busScrollView.contentView.animator().setBoundsOrigin(NSPoint(x: newx, y: 0))
        }, completionHandler: nil)
    }

    func connect(channel: Int, probe: Probe, addr: Int?) {

        if let addr = addr { emu?.setAsync(addrOption(channel), value: addr) }
        emu?.setAsync(probeOption(channel), value: probe.rawValue)
    }

    //
    // Action methods
    //

    @IBAction func laEnableAction(_ sender: NSButton!) {

        emu?.setAsync(.LA_CONNECT, enable: sender.state == .on)
    }

    @IBAction func beamtrapAction(_ sender: NSButton!) {

        guard let la = emu?.logicAnalyzer else { return }

        if sender.state == .on && !la.hasBeamtrap {
            do { try la.setBeamtrap(at: beamtrapAddr) } catch { NSSound.beep() }
        } else {
            la.enableBeamtrap(sender.state == .on)
        }
        refreshBeamtrap()
    }

    @IBAction func beamtrapPosAction(_ sender: NSTextField!) {

        guard let la = emu?.logicAnalyzer else { return }

        // An invalid position is rejected, and the field shows the old one again
        do { try la.moveBeamtrap(to: beamtrapAddr) } catch { NSSound.beep() }
        sender.abortEditing()
        refreshBeamtrap()
    }

    @IBAction func symAction(_ sender: NSButton!) {

        fullRefresh()
    }

    @IBAction func zoomInAction(_ sender: NSButton!) {

        zoom += 1
    }

    @IBAction func zoomOutAction(_ sender: NSButton!) {

        zoom -= 1
    }

    @IBAction func zoomSliderAction(_ sender: NSSlider!) {

        zoom = sender.doubleValue
    }

    @IBAction func comboButtonAction(_ sender: NSComboButton!) {

    }

    @IBAction func busProbeAction(_ sender: NSMenuItem!) {

        let preset = LogicAnalyzerInspector.presets[sender.tag % 128]
        connect(channel: sender.tag / 128, probe: preset.1, addr: preset.2)
    }

    @IBAction func busAddrAction(_ sender: NSTextField!) {

        if let addr = Int(sender.stringValue, radix: 16), addr <= 0xFFFF {
            connect(channel: sender.tag, probe: .MEMORY, addr: addr)
        } else {
            NSSound.beep()
        }
    }
}
