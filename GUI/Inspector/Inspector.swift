// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

// Base class of all inspector windows. Each panel is implemented by a subclass
// that is backed by its own XIB file.
class Inspector: DialogController {

    // The available inspector panels
    enum Panel: Int, CaseIterable {

        // The raw values are the tags of the menu items
        case cpu, memory, xray, cia, vicii, sid, events, logicAnalyzer

        var title: String {
            switch self {
            case .cpu:      return "CPU"
            case .memory:   return "Memory"
            case .xray:     return "XRay"
            case .cia:      return "CIAs"
            case .vicii:    return "VICII"
            case .sid:      return "SID"
            case .events:   return "Events"
            case .logicAnalyzer: return "Logic Analyzer"
            }
        }

        // Creates an inspector window showing this panel
        @MainActor func makeInspector(with controller: MyController) -> Inspector? {

            switch self {
            case .cpu:      return CPUInspector(with: controller, nibName: "CPUInspector")
            case .memory:   return MemoryInspector(with: controller, nibName: "MemoryInspector")
            case .xray:     return XRayInspector(with: controller, nibName: "XRayInspector")
            case .cia:      return CIAInspector(with: controller, nibName: "CIAInspector")
            case .vicii:    return VICIIInspector(with: controller, nibName: "VICIIInspector")
            case .sid:      return SIDInspector(with: controller, nibName: "SIDInspector")
            case .events:   return EventInspector(with: controller, nibName: "EventInspector")
            case .logicAnalyzer: return LogicAnalyzerInspector(with: controller, nibName: "LogicAnalyzerInspector")
            }
        }
    }

    let fmt3  = MyFormatter(radix: 16, min: 0, max: 0x7)
    let fmt4  = MyFormatter(radix: 16, min: 0, max: 0xF)
    let fmt6  = MyFormatter(radix: 16, min: 0, max: 0x3F)
    let fmt8  = MyFormatter(radix: 16, min: 0, max: 0xFF)
    let fmt9  = MyFormatter(radix: 16, min: 0, max: 0x1FF)
    let fmt10 = MyFormatter(radix: 16, min: 0, max: 0x3FF)
    let fmt12 = MyFormatter(radix: 16, min: 0, max: 0xFFF)
    let fmt16 = MyFormatter(radix: 16, min: 0, max: 0xFFFF)
    let fmt8b = MyFormatter(radix: 2, min: 0, max: 0xFF)
    let fmt16b = MyFormatter(radix: 2, min: 0, max: 0xFFFF)

    var format = 0 {
        didSet {
            switch format {
            case 0: hex = true; padding = false
            case 1: hex = true; padding = true
            case 2: hex = false; padding = false
            case 3: hex = false; padding = true
            default:
                fatalError()
            }
            emu?.setAsync(.DASM_NUMBERS, value: format)
        }
    }
    var hex = true {
        didSet {
            fmt3.radix = hex ? 16 : 10
            fmt4.radix = hex ? 16 : 10
            fmt6.radix = hex ? 16 : 10
            fmt8.radix = hex ? 16 : 10
            fmt9.radix = hex ? 16 : 10
            fmt12.radix = hex ? 16 : 10
            fmt16.radix = hex ? 16 : 10
            fullRefresh()
        }
    }
    var padding = false {
        didSet {
            fmt3.padding = padding
            fmt4.padding = padding
            fmt6.padding = padding
            fmt8.padding = padding
            fmt9.padding = padding
            fmt12.padding = padding
            fmt16.padding = padding
            fullRefresh()
        }
    }
    
    // Indicates that the configuration has changed (the refresh is coalesced)
    var configIsDirty = false

    var isRunning = true
    
    // The panel shown in this window (overridden by each subclass)
    var displayedPanel: Panel { fatalError("Subclass must override displayedPanel") }

    var toolbar: InspectorToolbar? { return window?.toolbar as? InspectorToolbar }
    var config: Configuration { return parent.config }
    
    // Used to determine the items to be refreshed
    var refreshCnt = 0
        
    deinit {
        loginfo(.lifetime)
    }
    
    override func dialogWillShow() {
        
        super.dialogWillShow()

        // Enter debug mode
        emu?.trackOnAsync()
        emu?.c64.autoInspectionMask = Int.max

        window?.title = displayedPanel.title

        // Adjust window height to match what we see in interface builder
        
        if let window = self.window {
            
            // let contentHeight: CGFloat = 440
            let toolbarHeight = window.frame.height - window.contentView!.frame.height
            // let totalHeight = contentHeight + toolbarHeight
            
            var frame = window.frame
            frame.size.height = frame.size.height - toolbarHeight // totalHeight
            window.setFrame(frame, display: true)
        }
    }
    
    /*
    override func showWindow(_ sender: Any?) {

        super.showWindow(self)

        // Enter debug mode
        emu?.trackOnAsync()
        emu?.c64.autoInspectionMask = Int.max
    }
    */
    
    override func dialogDidShow() {
        
        super.dialogDidShow()

        // Create toolbar
        window?.toolbar = InspectorToolbar(inspector: self)
        window?.toolbarStyle = .unifiedCompact

        // A visible title would push all toolbar items to the right
        window?.titleVisibility = .hidden
        refresh(full: true)
    }
    
    func fullRefresh() {
        
        refresh(full: true)
    }
    
    func continuousRefresh() {
        
        if configIsDirty {
            configIsDirty = false
            fullRefresh()
        }
        if isRunning { refresh(count: refreshCnt) }
        isRunning = emu?.running ?? false
        refreshCnt += 1
    }
    
    func refresh(count: Int = 0, full: Bool = false) {
        
        if window?.isVisible == false { return }

        refreshPanel(count: count, full: full)
        toolbar?.updateToolbar(full: full)
    }

    // Refreshes the panel contents (overridden by each subclass)
    func refreshPanel(count: Int, full: Bool) { }

    // Called after the window has been unregistered (overridden on demand)
    func panelWillClose() { }
    
    func process(messsage msg: Message) {

        switch msg.type {
                        
        case .CONFIG:
            
            // Several messages may arrive in a row, so refresh later (see continuousRefresh)
            configIsDirty = true
            
        case .POWER, .RUN, .PAUSE, .STEP, .RESET, .CPU_JUMPED:
            
            fullRefresh()
            
        case .EOF_REACHED, .EOL_REACHED, .RSH_UPDATE:
            
            fullRefresh()
            
        case .DISK_INSERT, .DISK_EJECT:
            
            fullRefresh()
            
        default:
            break
        }
    }
    
    @IBAction func refreshAction(_ sender: NSButton!) {

        refresh()
    }
}

extension Inspector {
    
    override func windowWillClose(_ notification: Notification) {
                
        // Unregister the inspector
        if let index = parent.inspectors.firstIndex(where: { $0 === self }) {
            
            parent.inspectors.remove(at: index)
        }
        panelWillClose()

        // Leave debug mode if no more inspectors are open
        if parent.inspectors.isEmpty {

            // Leave debug mode
            emu?.trackOffAsync()
            emu?.c64.autoInspectionMask = 0
        }
    }
}
