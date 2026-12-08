// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class SummarySettingsViewController: SettingsViewController {

    @IBOutlet weak var zoneButton: NSButton!
    @IBOutlet weak var modelImage: NSImageView!
    @IBOutlet weak var modelHeader: NSTextField!
    @IBOutlet weak var modelText: NSTextField!
    @IBOutlet weak var monitorText: NSTextField!
    @IBOutlet weak var profileText: NSTextField!

    // Preset menus (submenus of the preset button)
    var modelMenu = NSMenu()
    var monitorMenu = NSMenu()
    var profileMenu = NSMenu()

    // Menu entries. A model is listed with its PAL preset (see zoneAction).
    let modelItems: [(tag: Int, title: String, image: String)] = [

        (ModelPreset.PAL_OLD.rawValue, "Early C64", "c64_1"),
        (ModelPreset.PAL.rawValue, "C64", "c64_2"),
        (ModelPreset.PAL_II.rawValue, "C64 II", "c64_3")
    ]

    let monitorItems: [(tag: Int, title: String)] = [

        (MonitorPreset.TFT.rawValue, "TFT"),
        (MonitorPreset.CRT.rawValue, "CRT")
    ]

    let profileItems: [(tag: Int, title: String)] = [

        (ProfilePreset.DEFAULT.rawValue, "Default"),
        (ProfilePreset.GAMING.rawValue, "Gaming"),
        (ProfilePreset.ACCELERATED.rawValue, "Accelerated")
    ]

    override var showLock: Bool { true }

    override func viewDidLoad() {

        log(.lifetime)

        // Add the preset menus to the preset button
        let menu = presetPopup.menu!
        while menu.items.count > 2 { menu.removeItem(at: 2) }
        menu.addItem(NSMenuItem.separator())
        add(modelMenu, title: "Computer",
            items: modelItems.map { ($0.tag, $0.title) }, action: #selector(modelAction(_:)))
        add(monitorMenu, title: "Monitor", items: monitorItems, action: #selector(monitorAction(_:)))
        add(profileMenu, title: "Profile", items: profileItems, action: #selector(profileAction(_:)))

        zoneButton.target = self
        zoneButton.action = #selector(zoneAction(_:))
    }

    func add(_ submenu: NSMenu, title: String, items: [(tag: Int, title: String)], action: Selector) {

        for item in items {

            let menuItem = NSMenuItem(title: item.title, action: action, keyEquivalent: "")
            menuItem.target = self
            menuItem.tag = item.tag
            submenu.addItem(menuItem)
        }

        let menuItem = NSMenuItem(title: title, action: nil, keyEquivalent: "")
        menuItem.submenu = submenu
        presetPopup.menu!.addItem(menuItem)
    }

    //
    // Probing the configuration
    //

    // Checks whether the emulator is configured with the given preset options.
    // Options that apply to all components (id -1) are checked for the first component.
    func matches(_ options: [[NSNumber]]) -> Bool {

        guard let emu = emu else { return false }

        for o in options {

            guard let opt = Opt(rawValue: o[0].intValue) else { return false }
            if emu.get(opt, id: max(0, o[1].intValue)) != o[2].intValue { return false }
        }
        return true
    }

    // Returns the NTSC counterpart of a PAL model preset and vice versa
    func counterpart(_ model: ModelPreset) -> ModelPreset {

        switch model {
        case .PAL: return .NTSC
        case .PAL_II: return .NTSC_II
        case .PAL_OLD: return .NTSC_OLD
        case .NTSC: return .PAL
        case .NTSC_II: return .PAL_II
        case .NTSC_OLD: return .PAL_OLD
        default: return model
        }
    }

    // Returns the model preset that fits the current configuration, if any
    var currentModel: ModelPreset? {

        for item in modelItems {

            guard let model = ModelPreset(rawValue: item.tag) else { continue }

            // A model is available in a PAL and an NTSC version (see zoneAction)
            for preset in [model, counterpart(model)] {
                if matches(EmulatorProxy.options(forModel: preset)) { return preset }
            }
        }
        return nil
    }

    // Returns the menu item tag of a model preset (the tag of its PAL version)
    func tag(_ model: ModelPreset?) -> Int? {

        guard let model = model else { return nil }
        return pal(model) ? model.rawValue : counterpart(model).rawValue
    }

    func pal(_ model: ModelPreset) -> Bool {

        model == .PAL || model == .PAL_II || model == .PAL_OLD
    }

    // Returns the monitor preset that fits the current configuration, if any
    var currentMonitor: MonitorPreset? {

        for item in monitorItems {
            if let monitor = MonitorPreset(rawValue: item.tag),
               matches(EmulatorProxy.options(forMonitor: monitor)) { return monitor }
        }
        return nil
    }

    // Returns the profile preset that fits the current configuration, if any
    var currentProfile: ProfilePreset? {

        for item in profileItems {
            if let profile = ProfilePreset(rawValue: item.tag),
               matches(EmulatorProxy.options(forProfile: profile)) { return profile }
        }
        return nil
    }

    // The video format is determined by the VICII revision
    var pal: Bool {

        switch vc64.VICIIRev(rawValue: emu?.get(.VICII_REVISION) ?? 0) {
        case .NTSC_6567, .NTSC_6567_R56A, .NTSC_8562: return false
        default: return true
        }
    }

    //
    // Methods from SettingsViewController
    //

    override func refresh() {

        super.refresh()

        guard let emu = emu else { return }

        // The configuration can only be changed in power-off state
        presetPopup.isEnabled = emu.poweredOff
        zoneButton.isEnabled = emu.poweredOff

        // Check the presets that fit the current configuration
        let model = tag(currentModel)
        let monitor = currentMonitor
        let profile = currentProfile
        for item in modelMenu.items { item.state = item.tag == model ? .on : .off }
        for item in monitorMenu.items { item.state = item.tag == monitor?.rawValue ? .on : .off }
        for item in profileMenu.items { item.state = item.tag == profile?.rawValue ? .on : .off }

        // Video format
        zoneButton.image = NSImage(named: pal ? "FlagEU" : "FlagUSA")
        zoneButton.toolTip = pal ? "PAL" : "NTSC"

        // Describe the configuration
        let item = modelItems.first { $0.tag == model }
        modelHeader.stringValue = item?.title ?? "Custom C64"
        modelImage.image = NSImage(named: item?.image ?? "c64_2")
        let description = describeModel(emu)
        modelText.attributedStringValue = bulletList(description.features, font: modelText.font,
                                                     warnings: description.warnings)
        monitorText.attributedStringValue = bulletList(describeMonitor(emu), font: monitorText.font)
        profileText.attributedStringValue = bulletList(describeProfile(emu), font: profileText.font)
    }

    //
    // Description
    //

    // Returns the model features and the indices of the items to highlight as warnings
    func describeModel(_ emu: EmulatorProxy) -> (features: [String], warnings: IndexSet) {

        func value(_ opt: Opt, _ id: Int = 0) -> Int { emu.get(opt, id: id) }

        var features: [String] = []
        var warnings = IndexSet()

        //
        // Chips
        //

        features.append("MOS 6510 CPU at " + (pal ? "0.985 MHz" : "1.023 MHz"))

        let vicii: String
        switch vc64.VICIIRev(rawValue: value(.VICII_REVISION)) {
        case .PAL_6569_R1: vicii = "MOS 6569 R1"
        case .PAL_8565: vicii = "MOS 8565"
        case .NTSC_6567: vicii = "MOS 6567 R8"
        case .NTSC_6567_R56A: vicii = "MOS 6567 R56A"
        case .NTSC_8562: vicii = "MOS 8562"
        default: vicii = "MOS 6569 R3"
        }
        features.append("\(vicii) VICII")

        let sid = value(.SID_REV) == vc64.SIDRevision.MOS_8580.rawValue ? "MOS 8580" : "MOS 6581"
        let sids = (0...3).filter { value(.SID_ENABLE, $0) != 0 }.count
        features.append("\(sid) SID" + (sids > 1 ? " (\(spelledOut(sids).lowercased()) SIDs)" : ""))

        let cia = value(.CIA_REVISION) == vc64.CIARev.MOS_8521.rawValue ? "MOS 8521" : "MOS 6526"
        features.append("\(cia) CIAs")

        //
        // Roms
        //

        let kernal = emu.c64.kernalRom
        if kernal.crc != 0 {
            features.append("\(String(cString: kernal.title))")
            if kernal.vendor != .COMMODORE { warnings.insert(features.count - 1) }
        }

        let missing = [("Basic", emu.c64.basicRom), ("Character", emu.c64.charRom),
                       ("Kernal", emu.c64.kernalRom), ("Drive", emu.c64.vc1541Rom)]
            .filter { $0.1.crc == 0 }.map { $0.0 }
        if !missing.isEmpty {
            features.append("No " + list(missing) + " Rom" + (missing.count == 1 ? "" : "s") + " installed")
            warnings.insert(features.count - 1)
        }

        //
        // Peripherals
        //

        var drives: [String: Int] = [:]
        var order: [String] = []
        for n in 0...1 where emu.get(.DRV_CONNECT, drive: n) != 0 {
            let type: String
            switch vc64.DriveType(rawValue: emu.get(.DRV_TYPE, drive: n)) {
            case .VC1541: type = "VC1541"
            case .VC1541C: type = "VC1541C"
            default: type = "VC1541 II"
            }
            if drives[type] == nil { order.append(type) }
            drives[type, default: 0] += 1
        }
        for type in order {
            let count = drives[type]!
            features.append("\(spelledOut(count)) \(type) floppy drive" + (count == 1 ? "" : "s"))
        }
        if value(.DAT_CONNECT) != 0 { features.append("Datasette") }

        features.append(pal ? "PAL video (50 Hz)" : "NTSC video (60 Hz)")

        return (features, warnings)
    }

    // Returns the monitor settings
    func describeMonitor(_ emu: EmulatorProxy) -> [String] {

        func value(_ opt: Opt) -> Int { emu.get(opt) }

        var features: [String] = []

        var effects: [String] = []
        if value(.MON_SCANLINES) != 0 { effects.append("scanlines") }
        if value(.MON_DOTMASK) != 0 { effects.append("dot mask") }
        if value(.MON_BLOOM) != 0 { effects.append("bloom") }
        features.append(effects.isEmpty ? "Flat-panel picture" : "CRT look with " + list(effects))

        switch vc64.Palette(rawValue: value(.MON_PALETTE)) {
        case .BLACK_WHITE: features.append("Black-and-white picture")
        case .PAPER_WHITE: features.append("Paper-white picture")
        case .GREEN: features.append("Green monochrome picture")
        case .AMBER: features.append("Amber monochrome picture")
        case .SEPIA: features.append("Sepia picture")
        default: features.append("Color picture")
        }

        switch vc64.Upscaler(rawValue: value(.MON_UPSCALER)) {
        case .EPX_2X: features.append("EPX upscaler (2×)")
        case .XBR_4X: features.append("xBR upscaler (4×)")
        default:
            let soft = value(.MON_BLUR) != 0 && value(.MON_BLUR_RADIUS) > 0
            features.append(soft ? "Soft pixels" : "Sharp pixels")
        }

        return features
    }

    // Returns the profile settings
    func describeProfile(_ emu: EmulatorProxy) -> [String] {

        func value(_ opt: Opt, _ id: Int = 0) -> Int { emu.get(opt, id: id) }

        var features: [String] = []

        // Speed
        var warp: [String] = []
        if value(.C64_WARP_BOOT) > 0 { warp.append("\(value(.C64_WARP_BOOT))-second warp boot") }
        switch Warp(rawValue: value(.C64_WARP_MODE)) {
        case .AUTO: warp.append("warp during disk access")
        case .ALWAYS: warp.append("permanent warp")
        default: break
        }
        let warpText = warp.isEmpty ? "No warp mode" : list(warp)
        features.append(warpText.prefix(1).uppercased() + warpText.dropFirst())

        // Responsiveness
        var timing: [String] = []
        if value(.C64_RUN_AHEAD) > 0 { timing.append("\(value(.C64_RUN_AHEAD))-frame run-ahead") }
        if value(.C64_VSYNC) != 0 { timing.append("VSYNC") }
        features.append(timing.isEmpty ? "No run-ahead" : list(timing))

        // Accuracy
        var fastPaths: [String] = []
        if value(.VICII_POWER_SAVE) != 0 { fastPaths.append("VICII") }
        if (0...3).contains(where: { value(.SID_POWER_SAVE, $0) != 0 }) { fastPaths.append("SID") }
        if (0...1).contains(where: { emu.get(.DRV_POWER_SAVE, drive: $0) != 0 }) { fastPaths.append("drives") }
        features.append(fastPaths.isEmpty ? "No fast paths" : "Fast paths for " + list(fastPaths))

        let collisions = [value(.VICII_SS_COLLISIONS), value(.VICII_SB_COLLISIONS)].filter { $0 != 0 }.count
        switch collisions {
        case 0: features.append("No sprite collision checks")
        case 1: features.append("Partial sprite collision checks")
        default: features.append("Sprite collision checks")
        }

        return features
    }

    // Formats a list of items as a bullet list with a hanging indent. Items
    // whose indices are listed in 'warnings' are printed in the warning color.
    func bulletList(_ items: [String], font: NSFont?, warnings: IndexSet = []) -> NSAttributedString {

        let font = font ?? NSFont.systemFont(ofSize: NSFont.systemFontSize)
        let indent = CGFloat(16)

        let style = NSMutableParagraphStyle()
        style.tabStops = [NSTextTab(textAlignment: .left, location: indent)]
        style.defaultTabInterval = indent
        style.headIndent = indent
        style.paragraphSpacing = 4

        let color = modelText.textColor ?? NSColor.labelColor
        let result = NSMutableAttributedString()

        for (i, item) in items.enumerated() {

            let line = "•\t" + item + (i < items.count - 1 ? "\n" : "")
            result.append(NSAttributedString(
                string: line,
                attributes: [.font: font,
                             .foregroundColor: warnings.contains(i) ? NSColor.systemOrange : color,
                             .paragraphStyle: style]))
        }
        return result
    }

    func spelledOut(_ number: Int) -> String {

        let formatter = NumberFormatter()
        formatter.locale = Locale(identifier: "en_US")
        formatter.numberStyle = .spellOut

        let words = formatter.string(from: NSNumber(value: number)) ?? "\(number)"
        return words.prefix(1).uppercased() + words.dropFirst()
    }

    func list(_ items: [String]) -> String {

        switch items.count {
        case 0: return ""
        case 1: return items[0]
        default: return items.dropLast().joined(separator: ", ") + " and " + items.last!
        }
    }

    //
    // Action methods
    //

    @IBAction func zoneAction(_ sender: NSButton!) {

        guard let emu = emu, emu.poweredOff else { return }

        if let model = currentModel {

            // Switch to the other version of the same model
            emu.setAsyncModel(counterpart(model))

        } else {

            // Switch to the VICII revision of the same generation
            let pairs: [(pal: vc64.VICIIRev, ntsc: vc64.VICIIRev)] = [

                (.PAL_6569_R1, .NTSC_6567_R56A),
                (.PAL_6569_R3, .NTSC_6567),
                (.PAL_8565, .NTSC_8562)
            ]
            let current = emu.get(.VICII_REVISION)
            let pair = pairs.first { $0.pal.rawValue == current || $0.ntsc.rawValue == current } ?? pairs[1]
            let toNtsc = pal

            emu.setAsync(.VICII_REVISION, value: (toNtsc ? pair.ntsc : pair.pal).rawValue)
            emu.setAsync(.POWER_GRID, value: (toNtsc ? vc64.PowerGrid.STABLE_60HZ :
                                                       vc64.PowerGrid.STABLE_50HZ).rawValue)
        }
    }

    @objc func modelAction(_ sender: NSMenuItem!) {

        guard let emu = emu, emu.poweredOff else { return }

        // Keep the video format
        if let model = ModelPreset(rawValue: sender.tag) {
            emu.setAsyncModel(pal ? model : counterpart(model))
        }
    }

    @objc func monitorAction(_ sender: NSMenuItem!) {

        guard let emu = emu, emu.poweredOff else { return }

        if let monitor = MonitorPreset(rawValue: sender.tag) { emu.setAsyncMonitor(monitor) }
    }

    @objc func profileAction(_ sender: NSMenuItem!) {

        guard let emu = emu, emu.poweredOff else { return }

        if let profile = ProfilePreset(rawValue: sender.tag) { emu.setAsyncProfile(profile) }
    }

    override func preset(tag: Int) {

        guard let emu = emu, emu.poweredOff else { return }

        switch tag {

        case 0:

            // Standard settings
            emu.setAsyncModel(.PAL)
            emu.setAsyncMonitor(.TFT)
            emu.setAsyncProfile(.DEFAULT)

        default:
            fatalError()
        }
    }

    override func save() {

        log(.lifetime)

        // Save all settings the presets can change
        try? config?.saveRomUserDefaults()
        config?.saveHardwareUserDefaults()
        config?.saveVideoUserDefaults()
        config?.savePerformanceUserDefaults()
        config?.savePeripheralsUserDefaults()
    }
}
