// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import Carbon.HIToolbox

//
// Proxy extensions
//

@MainActor
extension DefaultsProxy {
    
    func load(url: URL) throws {
        
        let exc = ExceptionWrapper()
        load(url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }
    
    func load() {
        
        loginfo(.defaults, "Loading user defaults")
        
        do {
            let folder = try URL.appSupportFolder()
            let path = folder.appendingPathComponent("virtualc64.ini")
            
            do {
                try load(url: path)
                loginfo(.defaults, "Successfully loaded user defaults from file \(path)")
            } catch {
                warn("Failed to load user defaults from file \(path)")
            }
            
        } catch {
            warn("Failed to access application support folder")
        }
    }
    
    func save(url: URL) throws {
        
        let exc = ExceptionWrapper()
        save(url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }
    
    func save() {
        
        loginfo(.defaults, "Saving user defaults")
        
        do {
            let folder = try URL.appSupportFolder()
            let path = folder.appendingPathComponent("virtualc64.ini")
            
            do {
                try save(url: path)
                loginfo(.defaults, "Successfully saved user defaults to file \(path)")
            } catch {
                warn("Failed to save user defaults file \(path)")
            }
            
        } catch {
            warn("Failed to access application support folder")
        }
    }
    
    func register(_ key: String, _ val: String) {
        register(key, value: val)
    }
    func register(_ key: String, _ val: Bool) {
        register(key, value: val ? "1" : "0")
    }
    func register(_ key: String, _ val: Int) {
        register(key, value: "\(val)")
    }
    func register(_ key: String, _ val: UInt) {
        register(key, value: "\(val)")
    }
    func register(_ key: String, _ val: Float) {
        register(key, value: "\(val)")
    }
    func register(_ key: String, _ val: Double) {
        register(key, value: "\(val)")
    }
    func remove(_ option: vc64.Opt, _ nr: Int) {
        remove(option, nr: nr)
    }
    func remove(_ option: vc64.Opt, _ nr: [Int]) {
        for n in nr { remove(option, nr: n) }
    }
    func set(_ key: String, _ val: String) {
        setKey(key, value: val)
    }
    func set(_ key: String, _ val: Bool) {
        setKey(key, value: val ? "1" : "0")
    }
    func set(_ key: String, _ val: Int) {
        setKey(key, value: "\(val)")
    }
    func set(_ key: String, _ val: UInt) {
        setKey(key, value: "\(val)")
    }
    func set(_ key: String, _ val: Float) {
        setKey(key, value: "\(val)")
    }
    func set(_ key: String, _ val: Double) {
        setKey(key, value: "\(val)")
    }
    func set(_ option: vc64.Opt, _ val: Int) {
        setOpt(option, value: val)
    }
    func set(_ option: vc64.Opt, _ val: Bool) {
        setOpt(option, value: val ? 1 : 0)
    }
    func set(_ option: vc64.Opt, _ nr: Int, _ val: Int) {
        setOpt(option, nr: nr, value: val)
    }
    func set(_ option: vc64.Opt, _ nr: Int, _ val: Bool) {
        setOpt(option, nr: nr, value: val ? 1 : 0)
    }
    func set(_ option: vc64.Opt, _ nr: [Int], _ val: Int) {
        for n in nr { setOpt(option, nr: n, value: val) }
    }
    func set(_ option: vc64.Opt, _ nr: [Int], _ val: Bool) {
        for n in nr { setOpt(option, nr: n, value: val ? 1 : 0) }
    }
    func get(_ option: vc64.Opt) -> Int {
        return getOpt(option)
    }
    func get(_ option: vc64.Opt, _ nr: Int) -> Int {
        return getOpt(option, nr: nr)
    }
    func string(_ key: String) -> String {
        return getString(key) ?? ""
    }
    func bool(_ key: String) -> Bool {
        return getInt(key) != 0
    }
    func int(_ key: String) -> Int {
        return getInt(key)
    }
    func float(_ key: String) -> Float {
        return (getString(key) as NSString).floatValue
    }
    func double(_ key: String) -> Double {
        return (getString(key) as NSString).doubleValue
    }
    
    func register<T: Encodable>(_ key: String, encodable item: T) {
        
        let jsonData = try? JSONEncoder().encode(item)
        let jsonString = jsonData?.base64EncodedString() ?? ""
        register(key, jsonString)
    }
    
    func encode<T: Encodable>(_ key: String, _ item: T) {
        
        let jsonData = try? JSONEncoder().encode(item)
        let jsonString = jsonData?.base64EncodedString() ?? ""
        set(key, jsonString)
    }
    
    func decode<T: Decodable>(_ key: String, _ item: inout T) {
        
        if let jsonString = getString(key) {
            
            if let data = Data(base64Encoded: jsonString) {
                
                if let decoded = try? JSONDecoder().decode(T.self, from: data) {
                    item = decoded
                } else {
                    warn("Failed to decode \(jsonString)")
                }
                return
            }
        }
        warn("Failed to decode jsonString")
    }
}

//
// Paths
//

@MainActor
extension UserDefaults {
    
    static func romUrl(name: String) -> URL? {
        
        let folder = try? URL.appSupportFolder("Roms")
        return folder?.appendingPathComponent(name)
    }
    
    static func romUrl(fingerprint: Int) -> URL? {
        
        return romUrl(name: String(format: "%08x", fingerprint) + ".rom")
    }

    static func romUrl(crc32: UInt32) -> URL? {

        return romUrl(fingerprint: Int(crc32))
    }

    // The user defaults keys naming the installed Roms by checksum
    static let romKeys: [(RomType, String)] = [
        (.C64_BASIC, "BASIC_CRC"), (.C64_CHAR, "CHAR_CRC"),
        (.C64_KERNAL, "KERNAL_CRC"), (.C64_VC1541, "VC1541_CRC")
    ]

    /* Registers and scans the Rom library. The emulator looks up the Roms the
     * user defaults name by checksum, so this must happen before the first
     * emulator instance is created.
     */
    static func setupRomLibrary() {

        struct Once { @MainActor static var done = false }
        if Once.done { return }
        Once.done = true

        guard let folder = try? URL.appSupportFolder("Roms") else { return }

        migrateLegacyRoms()
        EmulatorProxy.addRomFolder(folder)
        let count = EmulatorProxy.scanRomFolders()
        loginfo(.lifetime, "Found \(count) Roms in \(folder.path)")
    }

    /* Older releases kept the installed Roms in basic.bin, char.bin,
     * kernal.bin and vc1541.bin. They are moved into the library and
     * referenced by checksum. (The old *_PATH keys vanish by themselves, as
     * loading drops unknown keys.)
     */
    private static func migrateLegacyRoms() {

        let fm = FileManager.default
        let defaults = EmulatorProxy.defaults!
        let legacy = ["BASIC_CRC": "basic.bin", "CHAR_CRC": "char.bin",
                      "KERNAL_CRC": "kernal.bin", "VC1541_CRC": "vc1541.bin"]

        for (_, key) in romKeys {

            guard let name = legacy[key], let url = romUrl(name: name),
                  let data = try? Data(contentsOf: url) else { continue }

            let crc = data.crc32
            guard let target = romUrl(crc32: crc) else { continue }

            loginfo(.defaults, "Migrating \(url.path) to \(target.path)")
            if fm.fileExists(atPath: target.path) {
                try? fm.removeItem(at: url)
            } else {
                try? fm.moveItem(at: url, to: target)
            }
            if defaults.getString(key) == "" {
                defaults.setKey(key, value: String(format: "%08X", crc))
                defaults.save()
            }
        }
    }
    
    static func mediaUrl(name: String) -> URL? {
        
        let folder = try? URL.appSupportFolder("Media")
        return folder?.appendingPathComponent(name)
    }
}

//
// User defaults (all)
//

@MainActor
extension DefaultsProxy {
    
    func registerUserDefaults() {
        
        loginfo(.defaults, "Registering user defaults")
        
        registerGeneralUserDefaults()
        registerControlsUserDefaults()
        registerDevicesUserDefaults()
        registerKeyboardUserDefaults()
        registerCapturesUserDefaults()
        
        registerHardwareUserDefaults()
        registerPeripheralsUserDefaults()
        registerPerformanceUserDefaults()
        registerAudioUserDefaults()
        registerVideoUserDefaults()
    }
}

@MainActor
extension Preferences {

    func applyUserDefaults() {
        
        loginfo(.defaults, "Applying user defaults")
        
        applyGeneralUserDefaults()
        applyControlsUserDefaults()
        applyDevicesUserDefaults()
        applyKeyboardUserDefaults()
        applyCapturesUserDefaults()
    }
}

@MainActor
extension Configuration {
    
    func applyUserDefaults() {
        
        loginfo(.defaults)
        
        applyHardwareUserDefaults()
        applyPeripheralsUserDefaults()
        applyPerformanceUserDefaults()
        applyAudioUserDefaults()
        applyVideoUserDefaults()
        applyServerUserDefaults()
    }
}

//
// User defaults (General)
//

struct Keys {
    
    struct Gen {
        
        // Fullscreen
        static let keepAspectRatio        = "General.FullscreenKeepAspectRatio"
        static let exitOnEsc              = "General.FullscreenExitOnEsc"
        
        // Mouse
        static let mouseHotkey              = "General.MouseHotkey"
        static let retainMouseByPressing    = "General.RetainMouseByPressing"
        static let retainMouseByClick       = "General.RetainMouseByClick"
        static let retainMouseByDoubleClick = "General.RetainMouseByDoubleClick"
        static let releaseMouseByPressing   = "General.ReleaseMouseByPressing"
        static let releaseMouseByShaking    = "General.ReleaseMouseByShaking"
        
        // Miscellaneous
        static let ejectWithoutAsking     = "General.EjectWithoutAsking"
        static let closeWithoutAsking     = "General.CloseWithoutAsking"
        static let pauseInBackground      = "General.PauseInBackground"
        static let preventSleepWhileRunning = "General.PreventSleepWhileRunning"
    }
}

@MainActor
extension DefaultsProxy {
    
    func registerGeneralUserDefaults() {
        
        loginfo(.defaults)
        
        // Fullscreen
        register(Keys.Gen.keepAspectRatio, false)
        register(Keys.Gen.exitOnEsc, true)
        
        // Mouse
        register(Keys.Gen.mouseHotkey, 0)
        register(Keys.Gen.retainMouseByPressing, true)
        register(Keys.Gen.retainMouseByClick, true)
        register(Keys.Gen.retainMouseByDoubleClick, false)
        register(Keys.Gen.releaseMouseByPressing, true)
        register(Keys.Gen.releaseMouseByShaking, true)
        
        // Misc
        register(Keys.Gen.ejectWithoutAsking, false)
        register(Keys.Gen.closeWithoutAsking, false)
        register(Keys.Gen.pauseInBackground, false)
        register(Keys.Gen.preventSleepWhileRunning, true)
    }
    
    func removeGeneralUserDefaults() {
        
        loginfo(.defaults)
        
        let keys = [ Keys.Gen.keepAspectRatio,
                     Keys.Gen.exitOnEsc,
                     
                     Keys.Gen.mouseHotkey,
                     Keys.Gen.retainMouseByPressing,
                     Keys.Gen.retainMouseByClick,
                     Keys.Gen.retainMouseByDoubleClick,
                     Keys.Gen.releaseMouseByPressing,
                     Keys.Gen.releaseMouseByShaking,
                     
                     Keys.Gen.ejectWithoutAsking,
                     Keys.Gen.closeWithoutAsking,
                     Keys.Gen.pauseInBackground,
                     Keys.Gen.preventSleepWhileRunning
        ]
        
        for key in keys { removeKey(key) }
    }
}

@MainActor
extension Preferences {
    
    func saveGeneralUserDefaults() {
        
        loginfo(.defaults)
        let defaults = EmulatorProxy.defaults!
        
        defaults.set(Keys.Gen.keepAspectRatio, keepAspectRatio)
        defaults.set(Keys.Gen.exitOnEsc, exitOnEsc)
        
        defaults.set(Keys.Gen.mouseHotkey, mouseHotkey)
        defaults.set(Keys.Gen.retainMouseByPressing, retainMouseByPressing)
        defaults.set(Keys.Gen.retainMouseByClick, retainMouseByClick)
        defaults.set(Keys.Gen.retainMouseByDoubleClick, retainMouseByDoubleClick)
        defaults.set(Keys.Gen.releaseMouseByPressing, releaseMouseByPressing)
        defaults.set(Keys.Gen.releaseMouseByShaking, releaseMouseByShaking)
        
        defaults.set(Keys.Gen.ejectWithoutAsking, ejectWithoutAsking)
        defaults.set(Keys.Gen.closeWithoutAsking, closeWithoutAsking)
        defaults.set(Keys.Gen.pauseInBackground, pauseInBackground)
        defaults.set(Keys.Gen.preventSleepWhileRunning, preventSleepWhileRunning)
        
        defaults.save()
    }
    
    func applyGeneralUserDefaults() {
        
        loginfo(.defaults)
        let defaults = EmulatorProxy.defaults!
        
        keepAspectRatio = defaults.bool(Keys.Gen.keepAspectRatio)
        exitOnEsc = defaults.bool(Keys.Gen.exitOnEsc)
        
        mouseHotkey = defaults.int(Keys.Gen.mouseHotkey)
        retainMouseByPressing = defaults.bool(Keys.Gen.retainMouseByPressing)
        retainMouseByClick = defaults.bool(Keys.Gen.retainMouseByClick)
        retainMouseByDoubleClick = defaults.bool(Keys.Gen.retainMouseByDoubleClick)
        releaseMouseByPressing = defaults.bool(Keys.Gen.releaseMouseByPressing)
        releaseMouseByShaking = defaults.bool(Keys.Gen.releaseMouseByShaking)
        
        ejectWithoutAsking = defaults.bool(Keys.Gen.ejectWithoutAsking)
        closeWithoutAsking = defaults.bool(Keys.Gen.closeWithoutAsking)
        pauseInBackground = defaults.bool(Keys.Gen.pauseInBackground)
        preventSleepWhileRunning = defaults.bool(Keys.Gen.preventSleepWhileRunning)
    }
}

//
// User defaults (Captures)
//

@MainActor
extension Keys {
    
    struct Cap {
        
        // Snapshots
        static let snapshotCompressor     = "Cap.SnapshotCompressor"
        static let snapshotAutoDelete     = "Cap.SnapshotAutoDelete"
        
        // Screenshots
        static let screenshotFormat       = "Cap.ScreenshotFormat"
        static let screenshotSource       = "Cap.ScreenshotSource"
        static let screenshotCutout       = "Cap.ScreenshotCutout"
        static let screenshotWidth        = "Cap.ScreenshotWidth"
        static let screenshotHeight       = "Cap.ScreenshotHeight"
    }
}

@MainActor
extension DefaultsProxy {
    
    func registerCapturesUserDefaults() {
        
        loginfo(.defaults)
        
        // Snapshots
        register(Keys.Cap.snapshotCompressor, Compressor.LZ4.rawValue)
        register(Keys.Cap.snapshotAutoDelete, true)
        
        // Screenshots
        register(Keys.Cap.screenshotFormat, NSBitmapImageRep.FileType.png.rawValue)
        register(Keys.Cap.screenshotSource, 0)
        register(Keys.Cap.screenshotCutout, 0)
        register(Keys.Cap.screenshotWidth, 1200)
        register(Keys.Cap.screenshotHeight, 900)
    }
    
    func removeCapturesUserDefaults() {
        
        loginfo(.defaults)
        
        let keys = [ Keys.Cap.snapshotCompressor,
                     Keys.Cap.snapshotAutoDelete,
                     
                     Keys.Cap.screenshotFormat,
                     Keys.Cap.screenshotSource,
                     Keys.Cap.screenshotCutout,
                     Keys.Cap.screenshotWidth,
                     Keys.Cap.screenshotHeight,
        ]
        
        for key in keys { removeKey(key) }
    }
}

@MainActor
extension Preferences {
    
    func saveCapturesUserDefaults() {
        
        loginfo(.defaults)
        let defaults = EmulatorProxy.defaults!
        
        defaults.set(Keys.Cap.snapshotCompressor, snapshotCompressorIntValue)
        defaults.set(Keys.Cap.snapshotAutoDelete, snapshotAutoDelete)
        
        defaults.set(Keys.Cap.screenshotFormat, screenshotFormatIntValue)
        defaults.set(Keys.Cap.screenshotSource, screenshotSourceIntValue)
        defaults.set(Keys.Cap.screenshotCutout, screenshotCutoutIntValue)
        defaults.set(Keys.Cap.screenshotWidth, screenshotWidth)
        defaults.set(Keys.Cap.screenshotHeight, screenshotHeight)
        
        defaults.save()
    }
    
    func applyCapturesUserDefaults() {
        
        loginfo(.defaults)
        let defaults = EmulatorProxy.defaults!
        
        snapshotCompressorIntValue = defaults.int(Keys.Cap.snapshotCompressor)
        snapshotAutoDelete = defaults.bool(Keys.Cap.snapshotAutoDelete)
        
        screenshotFormatIntValue = defaults.int(Keys.Cap.screenshotFormat)
        screenshotSourceIntValue = defaults.int(Keys.Cap.screenshotSource)
        screenshotCutoutIntValue = defaults.int(Keys.Cap.screenshotCutout)
        screenshotWidth = defaults.int(Keys.Cap.screenshotWidth)
        screenshotHeight = defaults.int(Keys.Cap.screenshotHeight)
    }
}

//
// User defaults (Controls)
//

@MainActor
extension Keys {
    
    struct Con {
        
        // Emulation keys
        static let mouseKeyMap           = "Controls.MouseKeyMap"
        static let joyKeyMap1            = "Controls.JoyKeyMap1"
        static let joyKeyMap2            = "Controls.JoyKeyMap2"
        static let disconnectJoyKeys     = "Controls.DisconnectKeys"
    }
}

@MainActor
extension DefaultsProxy {
    
    func registerControlsUserDefaults() {
        
        loginfo(.defaults)
        
        let emptyMap: [MacKey: Int] = [:]
        
        let stdKeyMap1: [MacKey: Int] = [
            
            MacKey(keyCode: kVK_LeftArrow): vc64.GamePadAction.PULL_LEFT.rawValue,
            MacKey(keyCode: kVK_RightArrow): vc64.GamePadAction.PULL_RIGHT.rawValue,
            MacKey(keyCode: kVK_UpArrow): vc64.GamePadAction.PULL_UP.rawValue,
            MacKey(keyCode: kVK_DownArrow): vc64.GamePadAction.PULL_DOWN.rawValue,
            MacKey(keyCode: kVK_Space): vc64.GamePadAction.PRESS_FIRE.rawValue
        ]
        
        let stdKeyMap2 = [
            
            MacKey(keyCode: kVK_ANSI_S): vc64.GamePadAction.PULL_LEFT.rawValue,
            MacKey(keyCode: kVK_ANSI_D): vc64.GamePadAction.PULL_RIGHT.rawValue,
            MacKey(keyCode: kVK_ANSI_E): vc64.GamePadAction.PULL_UP.rawValue,
            MacKey(keyCode: kVK_ANSI_X): vc64.GamePadAction.PULL_DOWN.rawValue,
            MacKey(keyCode: kVK_ANSI_C): vc64.GamePadAction.PRESS_FIRE.rawValue
        ]
        
        // Emulation keys
        register(Keys.Con.mouseKeyMap, encodable: emptyMap)
        register(Keys.Con.joyKeyMap1, encodable: stdKeyMap1)
        register(Keys.Con.joyKeyMap2, encodable: stdKeyMap2)
        register(Keys.Con.disconnectJoyKeys, true)
    }
    
    func removeControlsUserDefaults() {
        
        loginfo(.defaults)
        
        let keys = [ Keys.Con.mouseKeyMap,
                     Keys.Con.joyKeyMap1,
                     Keys.Con.joyKeyMap2,
                     Keys.Con.disconnectJoyKeys ]
        
        for key in keys { removeKey(key) }
    }
}

@MainActor
extension Preferences {
    
    func saveControlsUserDefaults() {
        
        loginfo(.defaults)
        let defaults = EmulatorProxy.defaults!
        
        defaults.encode(Keys.Con.mouseKeyMap, keyMaps[0])
        defaults.encode(Keys.Con.joyKeyMap1, keyMaps[1])
        defaults.encode(Keys.Con.joyKeyMap2, keyMaps[2])
        defaults.set(Keys.Con.disconnectJoyKeys, disconnectJoyKeys)
        
        defaults.save()
    }
    
    func applyControlsUserDefaults() {
        
        loginfo(.defaults)
        let defaults = EmulatorProxy.defaults!
        
        defaults.decode(Keys.Con.mouseKeyMap, &keyMaps[0])
        defaults.decode(Keys.Con.joyKeyMap1, &keyMaps[1])
        defaults.decode(Keys.Con.joyKeyMap2, &keyMaps[2])
        disconnectJoyKeys = defaults.bool(Keys.Con.disconnectJoyKeys)
    }
}

//
// User defaults (Devices)
//

@MainActor
extension Keys {
    
    struct Dev {
        
        static let mappings           = "Devices.Mappings"
    }
}

@MainActor
extension DefaultsProxy {
    
    func registerDevicesUserDefaults() {
        
    }
    
    func removeDevicesUserDefaults() {
        
    }
}

@MainActor
extension Preferences {
    
    func saveDevicesUserDefaults() {
        
        loginfo(.defaults)
        let defaults = EmulatorProxy.defaults!
        
        defaults.save()
    }
    
    func applyDevicesUserDefaults() {
        
        loginfo(.defaults)
    }
}

//
// User defaults (Keyboard)
//

@MainActor
extension Keys {
    
    struct Kbd {
        
        // Key map
        static let keyMap            = "Keyboard.KeyMap"
        static let mapKeysByPosition = "Keyboard.MapKeysByPosition"
    }
}

@MainActor
extension DefaultsProxy {
    
    func registerKeyboardUserDefaults() {
        
        loginfo(.defaults)
        
        // Emulation keys
        register(Keys.Kbd.keyMap, encodable: KeyboardController.standardKeyMap)
        register(Keys.Kbd.mapKeysByPosition, false)
    }
    
    func removeKeyboardUserDefaults() {
        
        loginfo(.defaults)
        
        let keys = [ Keys.Kbd.keyMap,
                     Keys.Kbd.mapKeysByPosition ]
        
        for key in keys { removeKey(key) }
    }
}

@MainActor
extension Preferences {
    
    func saveKeyboardUserDefaults() {
        
        loginfo(.defaults)
        let defaults = EmulatorProxy.defaults!
        
        defaults.encode(Keys.Kbd.keyMap, keyMap)
        defaults.set(Keys.Kbd.mapKeysByPosition, mapKeysByPosition)
        
        defaults.save()
    }
    
    func applyKeyboardUserDefaults() {
        
        loginfo(.defaults)
        let defaults = EmulatorProxy.defaults!
        
        defaults.decode(Keys.Kbd.keyMap, &keyMap)
        mapKeysByPosition = defaults.bool(Keys.Kbd.mapKeysByPosition)
    }
}

//
// User defaults (Roms)
//

@MainActor
extension Configuration {

    func loadRomUserDefaults() {

        loginfo(.defaults)

        guard let emu = emu else { return }
        let defaults = EmulatorProxy.defaults!

        emu.suspend()
        defer { emu.resume() }

        for (type, key) in UserDefaults.romKeys {

            guard let crc = UInt32(defaults.getString(key), radix: 16),
                  let url = UserDefaults.romUrl(crc32: crc) else { continue }
            try? emu.loadRom(type, url: url)
        }
    }

    func saveRomUserDefaults() throws {

        loginfo(.defaults)

        guard let emu = emu else { return }
        let defaults = EmulatorProxy.defaults!

        emu.suspend()
        defer { emu.resume() }

        // Roms are referenced by checksum and kept in the Rom library
        var added = false
        for (type, key) in UserDefaults.romKeys {

            let crc = emu.c64.getRomTraits(type).crc
            if crc == 0 { defaults.setKey(key, value: ""); continue }

            guard let url = UserDefaults.romUrl(crc32: crc) else {
                throw AppError(what: "Failed to save ROM. Missing URL.")
            }
            if !FileManager.default.fileExists(atPath: url.path) {
                try emu.saveRom(type, url: url)
                added = true
            }
            defaults.setKey(key, value: String(format: "%08X", crc))
        }
        if added { EmulatorProxy.scanRomFolders() }

        defaults.save()
    }
}

//
// User defaults (Hardware)
//

@MainActor
extension DefaultsProxy {
    
    func registerHardwareUserDefaults() {
        
        loginfo(.defaults)
        // No GUI related items in this sections
    }
    
    func removeHardwareUserDefaults() {
        
        loginfo(.defaults)
        
        remove(.VICII_REVISION)
        remove(.VICII_GRAY_DOT_BUG)
        remove(.VICII_POWER_SAVE)
        
        remove(.CIA_REVISION)
        remove(.CIA_TIMER_B_BUG)
        
        remove(.SID_REV, [0, 1, 2, 3])
        remove(.SID_FILTER, [0, 1, 2, 3])
        remove(.SID_ENABLE, [0, 1, 2, 3])
        remove(.SID_ADDRESS, [0, 1, 2, 3])
        
        remove(.GLUE_LOGIC)
        remove(.POWER_GRID)
        
        remove(.MEM_INIT_PATTERN)
    }
}

@MainActor
extension Configuration {
    
    func saveHardwareUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            
            defaults.set(.VICII_REVISION, vicRevision)
            defaults.set(.VICII_GRAY_DOT_BUG, vicGrayDotBug)
            
            defaults.set(.CIA_REVISION, ciaRevision)
            defaults.set(.CIA_TIMER_B_BUG, ciaTimerBBug)
            
            defaults.set(.SID_REV, [0, 1, 2, 3], sidRevision)
            defaults.set(.SID_FILTER, [0, 1, 2, 3], sidFilter)
            defaults.set(.SID_ENABLE, 1, sidEnable1)
            defaults.set(.SID_ENABLE, 2, sidEnable2)
            defaults.set(.SID_ENABLE, 3, sidEnable3)
            defaults.set(.SID_ADDRESS, 1, sidAddress1)
            defaults.set(.SID_ADDRESS, 2, sidAddress2)
            defaults.set(.SID_ADDRESS, 3, sidAddress3)
            
            defaults.set(.GLUE_LOGIC, glueLogic)
            defaults.set(.POWER_GRID, powerGrid)
            
            defaults.set(.MEM_INIT_PATTERN, ramPattern)
            
            defaults.save()
            
            emu.resume()
        }
    }
    
    func applyHardwareUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            
            vicRevision = defaults.get(.VICII_REVISION)
            vicGrayDotBug = defaults.get(.VICII_GRAY_DOT_BUG) != 0
            
            ciaRevision = defaults.get(.CIA_REVISION)
            ciaTimerBBug = defaults.get(.CIA_TIMER_B_BUG) != 0
            
            sidRevision = defaults.get(.SID_REV, 0)
            sidFilter = defaults.get(.SID_FILTER, 0) != 0
            sidEnable1 = defaults.get(.SID_ENABLE, 1) != 0
            sidEnable2 = defaults.get(.SID_ENABLE, 2) != 0
            sidEnable3 = defaults.get(.SID_ENABLE, 3) != 0
            sidAddress1 = defaults.get(.SID_ADDRESS, 1)
            sidAddress2 = defaults.get(.SID_ADDRESS, 2)
            sidAddress3 = defaults.get(.SID_ADDRESS, 3)
            
            glueLogic = defaults.get(.GLUE_LOGIC)
            powerGrid = defaults.get(.POWER_GRID)
            
            ramPattern = defaults.get(.MEM_INIT_PATTERN)
            
            emu.resume()
        }
    }
}

//
// User defaults (Peripherals)
//

@MainActor
extension Keys {
    
    struct Per {
        
        // Ports
        static let gameDevice1      = "Peripherals.ControlPort1"
        static let gameDevice2      = "Peripherals.ControlPort2"
    }
}

@MainActor
extension DefaultsProxy {
    
    func registerPeripheralsUserDefaults() {
        
        loginfo(.defaults)
        
        // Port assignments
        register(Keys.Per.gameDevice1, -1)
        register(Keys.Per.gameDevice2, -1)
    }
    
    func removePeripheralsUserDefaults() {
        
        loginfo(.defaults)
        
        remove(.DRV_CONNECT, [0, 1])
        remove(.DRV_TYPE, [0, 1])
        remove(.DRV_RAM, [0, 1])
        remove(.DRV_PARCABLE, [0, 1])
        remove(.DRV_AUTO_CONFIG, [0, 1])
        remove(.DAT_CONNECT)
        remove(.DAT_MODEL)
        remove(.AUTOFIRE)
        remove(.AUTOFIRE_BURSTS)
        remove(.AUTOFIRE_BULLETS)
        remove(.AUTOFIRE_DELAY)
        removeKey(Keys.Per.gameDevice1)
        removeKey(Keys.Per.gameDevice2)
    }
}

@MainActor
extension Configuration {
    
    func savePeripheralsUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            
            defaults.set(.DRV_CONNECT, 0, drive8Connected)
            defaults.set(.DRV_TYPE, 0, drive8Type)
            defaults.set(.DRV_RAM, 0, drive8Ram)
            defaults.set(.DRV_PARCABLE, 0, drive8ParCable)
            defaults.set(.DRV_AUTO_CONFIG, 0, drive8AutoConf)
            
            defaults.set(.DRV_CONNECT, 1, drive9Connected)
            defaults.set(.DRV_TYPE, 1, drive9Type)
            defaults.set(.DRV_RAM, 1, drive9Ram)
            defaults.set(.DRV_PARCABLE, 1, drive9ParCable)
            defaults.set(.DRV_AUTO_CONFIG, 1, drive9AutoConf)
            
            defaults.set(Keys.Per.gameDevice1, gameDevice1)
            defaults.set(Keys.Per.gameDevice2, gameDevice2)
            
            defaults.set(.DAT_CONNECT, datasetteConnected)
            defaults.set(.DAT_MODEL, datasetteModel)
            
            defaults.set(.MOUSE_MODEL, mouseModel)
            defaults.set(.PADDLE_ORIENTATION, paddleOrientation)
            
            defaults.set(.AUTOFIRE, autofire)
            defaults.set(.AUTOFIRE_BURSTS, autofireBursts)
            defaults.set(.AUTOFIRE_BULLETS, autofireBullets)
            defaults.set(.AUTOFIRE_DELAY, autofireFrequency)
            
            defaults.save()
            
            emu.resume()
        }
    }
    
    func applyPeripheralsUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            
            drive8Connected = defaults.get(.DRV_CONNECT, 0) != 0
            drive8Type = defaults.get(.DRV_TYPE, 0)
            drive8Ram = defaults.get(.DRV_RAM, 0)
            drive8ParCable = defaults.get(.DRV_PARCABLE, 0)
            drive8AutoConf = defaults.get(.DRV_AUTO_CONFIG, 0) != 0
            
            drive9Connected = defaults.get(.DRV_CONNECT, 1) != 0
            drive9Type = defaults.get(.DRV_TYPE, 1)
            drive9Ram = defaults.get(.DRV_RAM, 1)
            drive9ParCable = defaults.get(.DRV_PARCABLE, 1)
            drive9AutoConf = defaults.get(.DRV_AUTO_CONFIG, 1) != 0
            
            gameDevice1 = defaults.int(Keys.Per.gameDevice1)
            gameDevice2 = defaults.int(Keys.Per.gameDevice2)
            
            datasetteConnected = defaults.get(.DAT_CONNECT) != 0
            datasetteModel = defaults.get(.DAT_MODEL)
            
            mouseModel = defaults.get(.MOUSE_MODEL)
            paddleOrientation = defaults.get(.PADDLE_ORIENTATION)
            
            autofire = defaults.get(.AUTOFIRE) != 0
            autofireBursts = defaults.get(.AUTOFIRE_BURSTS) != 0
            autofireBullets = defaults.get(.AUTOFIRE_BULLETS)
            autofireFrequency = defaults.get(.AUTOFIRE_DELAY)
            
            emu.resume()
        }
    }
}

//
// User defaults (Performance)
//

@MainActor
extension DefaultsProxy {
    
    func registerPerformanceUserDefaults() {
        
        loginfo(.defaults)
        // No GUI related items in this sections
    }
    
    func removePerformanceUserDefaults() {
        
        loginfo(.defaults)
        
        remove(.DRV_POWER_SAVE, [0, 1])
        remove(.VICII_POWER_SAVE)
        remove(.VICII_SS_COLLISIONS)
        remove(.VICII_SB_COLLISIONS)
        remove(.SID_POWER_SAVE, [0, 1, 2, 3])
        remove(.C64_WARP_MODE)
        remove(.C64_WARP_BOOT)
        remove(.C64_SPEED_BOOST)
        remove(.C64_VSYNC)
        remove(.C64_RUN_AHEAD)
    }
}

@MainActor
extension Configuration {
    
    func savePerformanceUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            
            defaults.set(.DRV_POWER_SAVE, 0, drive8PowerSave)
            defaults.set(.DRV_POWER_SAVE, 1, drive9PowerSave)
            defaults.set(.SID_POWER_SAVE, [0, 1, 2, 3], sidPowerSave)
            defaults.set(.VICII_POWER_SAVE, viciiPowerSave)
            defaults.set(.VICII_SS_COLLISIONS, ssCollisions)
            defaults.set(.VICII_SB_COLLISIONS, sbCollisions)
            defaults.set(.C64_WARP_MODE, warpMode)
            defaults.set(.C64_WARP_BOOT, warpBoot)
            defaults.set(.C64_SPEED_BOOST, speedBoost)
            defaults.set(.C64_VSYNC, vsync)
            defaults.set(.C64_RUN_AHEAD, runAhead)
            
            defaults.save()
            
            emu.resume()
        }
    }
    
    func applyPerformanceUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            
            drive8PowerSave = defaults.get(.DRV_POWER_SAVE, 0) != 0
            drive9PowerSave = defaults.get(.DRV_POWER_SAVE, 1) != 0
            sidPowerSave = defaults.get(.SID_POWER_SAVE, 0) != 0
            viciiPowerSave = defaults.get(.VICII_POWER_SAVE) != 0
            ssCollisions = defaults.get(.VICII_SS_COLLISIONS) != 0
            sbCollisions = defaults.get(.VICII_SB_COLLISIONS) != 0
            warpMode = defaults.get(.C64_WARP_MODE)
            warpBoot = defaults.get(.C64_WARP_BOOT)
            speedBoost = defaults.get(.C64_SPEED_BOOST)
            vsync = defaults.get(.C64_VSYNC) != 0
            runAhead = defaults.get(.C64_RUN_AHEAD)
            
            emu.resume()
        }
    }
}

//
// User defaults (Audio)
//

@MainActor
extension DefaultsProxy {
    
    func registerAudioUserDefaults() {
        
        loginfo(.defaults)
        // No GUI related items in this sections
    }
    
    func removeAudioUserDefaults() {
        
        loginfo(.defaults)
        
        remove(.SID_ENGINE, [0, 1, 2, 3])
        remove(.SID_SAMPLING, [0, 1, 2, 3])
        remove(.SID_FILTER, [0, 1, 2, 3])
        remove(.AUD_VOL0)
        remove(.AUD_VOL1)
        remove(.AUD_VOL2)
        remove(.AUD_VOL3)
        remove(.AUD_PAN0)
        remove(.AUD_PAN1)
        remove(.AUD_PAN2)
        remove(.AUD_PAN3)
        remove(.AUD_VOL_L)
        remove(.AUD_VOL_R)
        remove(.AUD_BUFFER_SIZE)
        remove(.AUD_ASR)
        remove(.DRV_STEP_VOL, [0, 1])
        remove(.DRV_INSERT_VOL, [0, 1])
        remove(.DRV_EJECT_VOL, [0, 1])
        remove(.DRV_PAN, [0, 1])
    }
}

@MainActor
extension Configuration {
    
    func saveAudioUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            
            defaults.set(.AUD_VOL0, vol0)
            defaults.set(.AUD_VOL1, vol1)
            defaults.set(.AUD_VOL2, vol2)
            defaults.set(.AUD_VOL3, vol3)
            defaults.set(.AUD_PAN0, pan0)
            defaults.set(.AUD_PAN1, pan1)
            defaults.set(.AUD_PAN2, pan2)
            defaults.set(.AUD_PAN3, pan3)
            defaults.set(.AUD_VOL_L, volL)
            defaults.set(.AUD_VOL_R, volR)
            defaults.set(.AUD_BUFFER_SIZE, audioBufferSize)
            defaults.set(.AUD_ASR, asr)
            defaults.set(.SID_ENGINE, [0, 1, 2, 3], sidEngine)
            defaults.set(.SID_SAMPLING, [0, 1, 2, 3], sidSampling)
            defaults.set(.DRV_PAN, 0, drive8Pan)
            defaults.set(.DRV_PAN, 1, drive9Pan)
            defaults.set(.DRV_STEP_VOL, [0, 1], stepVolume)
            defaults.set(.DRV_INSERT_VOL, [0, 1], insertVolume)
            defaults.set(.DRV_EJECT_VOL, [0, 1], ejectVolume)
            defaults.set(.SID_FILTER, [0, 1, 2, 3], sidFilter)
            defaults.save()
            
            emu.resume()
        }
    }
    
    func applyAudioUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            
            vol0 = defaults.get(.AUD_VOL0)
            vol1 = defaults.get(.AUD_VOL1)
            vol2 = defaults.get(.AUD_VOL2)
            vol3 = defaults.get(.AUD_VOL3)
            
            pan0 = defaults.get(.AUD_PAN0)
            pan1 = defaults.get(.AUD_PAN1)
            pan2 = defaults.get(.AUD_PAN2)
            pan3 = defaults.get(.AUD_PAN3)
            
            drive8Pan = defaults.get(.DRV_PAN, 0)
            drive9Pan = defaults.get(.DRV_PAN, 1)
            
            volL = defaults.get(.AUD_VOL_L)
            volR = defaults.get(.AUD_VOL_R)
            audioBufferSize = defaults.get(.AUD_BUFFER_SIZE)
            asr = defaults.get(.AUD_ASR)
            sidEngine = defaults.get(.SID_ENGINE, 0)
            sidSampling = defaults.get(.SID_SAMPLING, 0)
            stepVolume = defaults.get(.DRV_STEP_VOL, 0)
            insertVolume = defaults.get(.DRV_INSERT_VOL, 0)
            ejectVolume = defaults.get(.DRV_EJECT_VOL, 0)
            sidFilter = defaults.get(.SID_FILTER, 0) != 0
            
            emu.resume()
        }
    }
}

//
// User defaults (Video)
//

@MainActor
extension DefaultsProxy {
    
    func registerVideoUserDefaults() {
        
        loginfo(.defaults)
        // No GUI related keys in this category
    }
    
    func removeVideoUserDefaults() {
        
        loginfo(.defaults)
        
        removeColorUserDefaults()
        removeGeometryUserDefaults()
        removeShaderUserDefaults()
    }
    
    func removeColorUserDefaults() {
        
        loginfo(.defaults)
        
        remove(.MON_PALETTE)
        remove(.MON_BRIGHTNESS)
        remove(.MON_CONTRAST)
        remove(.MON_SATURATION)
    }
    
    func removeGeometryUserDefaults() {
        
        loginfo(.defaults)
        
        remove(.MON_HCENTER)
        remove(.MON_VCENTER)
        remove(.MON_HZOOM)
        remove(.MON_VZOOM)
    }
    
    func removeShaderUserDefaults() {
        
        loginfo(.defaults)
        
        remove(.MON_UPSCALER)
        remove(.MON_BLUR)
        remove(.MON_BLUR_RADIUS)
        remove(.MON_BLOOM)
        remove(.MON_BLOOM_RADIUS)
        remove(.MON_BLOOM_BRIGHTNESS)
        remove(.MON_BLOOM_WEIGHT)
        remove(.MON_DOTMASK)
        remove(.MON_DOTMASK_BRIGHTNESS)
        remove(.MON_SCANLINES)
        remove(.MON_SCANLINE_BRIGHTNESS)
        remove(.MON_SCANLINE_WEIGHT)
        remove(.MON_DISALIGNMENT)
        remove(.MON_DISALIGNMENT_H)
        remove(.MON_DISALIGNMENT_V)
    }
}

@MainActor
extension Configuration {
    
    func saveVideoUserDefaults() {
        
        loginfo(.defaults)
        
        saveColorUserDefaults()
        saveGeometryUserDefaults()
        saveShaderUserDefaults()
    }
    
    func saveColorUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            defaults.set(.MON_PALETTE, palette)
            defaults.set(.MON_BRIGHTNESS, brightness)
            defaults.set(.MON_CONTRAST, contrast)
            defaults.set(.MON_SATURATION, saturation)
            defaults.save()
            
            emu.resume()
        }
    }
    
    func saveGeometryUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            defaults.set(.MON_HCENTER, hCenter)
            defaults.set(.MON_VCENTER, vCenter)
            defaults.set(.MON_HZOOM, hZoom)
            defaults.set(.MON_VZOOM, vZoom)
            defaults.save()
            
            emu.resume()
        }
    }
    
    func saveShaderUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            defaults.set(.MON_UPSCALER, upscaler)
            defaults.set(.MON_BLUR, blur)
            defaults.set(.MON_BLUR_RADIUS, blurRadius)
            defaults.set(.MON_BLOOM, bloom)
            defaults.set(.MON_BLOOM_RADIUS, bloomRadius)
            defaults.set(.MON_BLOOM_BRIGHTNESS, bloomBrightness)
            defaults.set(.MON_BLOOM_WEIGHT, bloomWeight)
            defaults.set(.MON_DOTMASK, dotMask)
            defaults.set(.MON_DOTMASK_BRIGHTNESS, dotMaskBrightness)
            defaults.set(.MON_SCANLINES, scanlines)
            defaults.set(.MON_SCANLINE_BRIGHTNESS, scanlineBrightness)
            defaults.set(.MON_SCANLINE_WEIGHT, scanlineWeight)
            defaults.set(.MON_DISALIGNMENT, disalignment)
            defaults.set(.MON_DISALIGNMENT_H, disalignmentH)
            defaults.set(.MON_DISALIGNMENT_V, disalignmentV)
            defaults.save()
            
            emu.resume()
        }
    }
    
    func applyVideoUserDefaults() {
        
        loginfo(.defaults)
        
        applyColorUserDefaults()
        applyGeometryUserDefaults()
        applyShaderUserDefaults()
    }
    
    func applyColorUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            palette = defaults.get(.MON_PALETTE)
            brightness = defaults.get(.MON_BRIGHTNESS)
            contrast = defaults.get(.MON_CONTRAST)
            saturation = defaults.get(.MON_SATURATION)
            
            emu.resume()
        }
    }
    
    func applyGeometryUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            
            hCenter = defaults.get(.MON_HCENTER)
            vCenter = defaults.get(.MON_VCENTER)
            hZoom = defaults.get(.MON_HZOOM)
            vZoom = defaults.get(.MON_VZOOM)
            
            emu.resume()
        }
    }
    
    func applyShaderUserDefaults() {
        
        loginfo(.defaults)
        
        if let emu = emu {
            
            emu.suspend()
            
            let defaults = EmulatorProxy.defaults!
            
            upscaler = defaults.get(.MON_UPSCALER)
            blur = defaults.get(.MON_BLUR)
            blurRadius = defaults.get(.MON_BLUR_RADIUS)
            bloom = defaults.get(.MON_BLOOM)
            bloomRadius = defaults.get(.MON_BLOOM_RADIUS)
            bloomBrightness = defaults.get(.MON_BLOOM_BRIGHTNESS)
            bloomWeight = defaults.get(.MON_BLOOM_WEIGHT)
            dotMask = defaults.get(.MON_DOTMASK)
            dotMaskBrightness = defaults.get(.MON_DOTMASK_BRIGHTNESS)
            scanlines = defaults.get(.MON_SCANLINES)
            scanlineBrightness = defaults.get(.MON_SCANLINE_BRIGHTNESS)
            scanlineWeight = defaults.get(.MON_SCANLINE_WEIGHT)
            disalignment = defaults.get(.MON_DISALIGNMENT)
            disalignmentH = defaults.get(.MON_DISALIGNMENT_H)
            disalignmentV = defaults.get(.MON_DISALIGNMENT_V)
            
            emu.resume()
        }
    }
}

//
// User defaults (Server)
//

@MainActor
extension Keys {

    struct Ser {

        static let rshConnect       = "Server.Rsh.Connect"
        static let rshPort          = "Server.Rsh.Port"
        static let rpcConnect       = "Server.Rpc.Connect"
        static let rpcPort          = "Server.Rpc.Port"
        static let promConnect      = "Server.Prom.Connect"
        static let promPort         = "Server.Prom.Port"
        static let mcpConnect       = "Server.Mcp.Connect"
        static let mcpPort          = "Server.Mcp.Port"
    }
}

@MainActor
extension DefaultsProxy {

    func registerServerUserDefaults() {

        loginfo(.defaults)
        // No GUI related items in this sections    }
    }

    func removeServerUserDefaults() {

        loginfo(.defaults)

        remove(.SRV_ENABLE, [0, 1, 2, 3, 4])
        remove(.SRV_PORT, [0, 1, 2, 3, 4])
    }
}

@MainActor
extension Configuration {

    func saveServerUserDefaults() {

        loginfo(.defaults)

        if let emu = emu {

            emu.suspend()

            let defaults = EmulatorProxy.defaults!

            defaults.set(.SRV_ENABLE, 0, rshServerEnable)
            defaults.set(.SRV_PORT, 0, rshServerPort)
            defaults.set(.SRV_ENABLE, 1, rpcServerEnable)
            defaults.set(.SRV_PORT, 1, rpcServerPort)
            defaults.set(.SRV_ENABLE, 3, promServerEnable)
            defaults.set(.SRV_PORT, 3, promServerPort)
            defaults.set(.SRV_ENABLE, 4, mcpServerEnable)
            defaults.set(.SRV_PORT, 4, mcpServerPort)

            defaults.save()

            emu.resume()
        }
    }

    func applyServerUserDefaults() {

        loginfo(.defaults)

        if let emu = emu {

            emu.suspend()

            let defaults = EmulatorProxy.defaults!

            rshServerEnable = defaults.get(.SRV_ENABLE, 0) != 0
            rshServerPort = defaults.get(.SRV_PORT, 0)
            rpcServerEnable = defaults.get(.SRV_ENABLE, 1) != 0
            rpcServerPort = defaults.get(.SRV_PORT, 1)
            promServerEnable = defaults.get(.SRV_ENABLE, 3) != 0
            promServerPort = defaults.get(.SRV_PORT, 3)
            mcpServerEnable = defaults.get(.SRV_ENABLE, 4) != 0
            mcpServerPort = defaults.get(.SRV_PORT, 4)

            emu.resume()
        }
    }
}
