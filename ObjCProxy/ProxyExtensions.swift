// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

//
// Factory extensions
//

extension RVMProxy {

    // Opens an existing RVM, refusing those of other platforms
    static func open(url: URL) throws -> RVMProxy {

        let exc = ExceptionWrapper()
        let result = RVMProxy.open(with: url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
        guard let rvm = result else { throw AppError(what: "Failed to open \(url.path).") }
        if !rvm.isC64 { throw AppError(what: "\(url.lastPathComponent) does not contain a C64.") }
        return rvm
    }
}

//
// Exception passing
//

@MainActor
extension EmulatorProxy {

    func launch() throws {
        
        let exc = ExceptionWrapper()
        launch(exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func launch(listener: MessageListener) throws
    {
        let exc = ExceptionWrapper()
        launch(listener, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func checkReady() throws {
        
        let exc = ExceptionWrapper()
        checkReady(exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func powerOnAsync() throws {
        
        let exc = ExceptionWrapper()
        power(onAsync: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func runAsync() throws {
        
        let exc = ExceptionWrapper()
        runAsync(exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func exportConfig(url: URL) throws {

        let exc = ExceptionWrapper()
        exportConfig(url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func loadRom(url: URL) throws {

        let exc = ExceptionWrapper()
        loadRom(url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func loadRom(_ type: vc64.RomType, url: URL) throws {

        let exc = ExceptionWrapper()
        loadRom(url, exception: exc, type: type)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func saveRom(_ type: vc64.RomType, url: URL) throws {

        let exc = ExceptionWrapper()
        save(type, url: url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func flash(url: URL) throws {

        let exc = ExceptionWrapper()
        flashFile(url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }
}

@MainActor
extension C64Proxy {

    func loadSnapshot(url: URL) throws {

        let exc = ExceptionWrapper()
        loadSnapshot(from: url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func saveSnapshot(url: URL, compressor: Compressor) throws {

        let exc = ExceptionWrapper()
        saveSnapshot(to: url, compressor: compressor, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func loadWorkspace(url: URL) throws {
        
        let exc = ExceptionWrapper()
        loadWorkspace(url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    // Loads an RVM, which becomes the machine's RVM
    func loadVm(url: URL, snapshot: String? = nil) throws {

        let exc = ExceptionWrapper()
        loadVm(url, snapshot: snapshot, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func removeSnapshot(uuid: String) throws {

        let exc = ExceptionWrapper()
        removeSnapshot(uuid, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    // Stores an encoded image in the machine's RVM. Returns the screenshot's UUID.
    @discardableResult
    func saveScreenshot(data: Data, extension ext: String) throws -> String {

        let exc = ExceptionWrapper()
        let uuid = saveScreenshot(data, extension: ext, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
        return uuid ?? ""
    }

    func removeScreenshot(uuid: String) throws {

        let exc = ExceptionWrapper()
        removeScreenshot(uuid, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }
}

@MainActor
extension ExpansionPortProxy {

    func attachCartridge(_ url: URL, reset: Bool) throws {
        
        let exc = ExceptionWrapper()
        attachCartridge(url, reset: reset, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func write(toFile url: URL) throws {
        
        let exc = ExceptionWrapper()
        write(toFile: url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }
}

@MainActor
extension DriveProxy {

    func insert(url: URL, protected wp: Bool) throws {
        
        let exc = ExceptionWrapper()
        insert(url, protected: wp, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func insert(format: FSFormat, name: String, url: URL? = nil) throws {
    
        let exc = ExceptionWrapper()
        insertBlankDisk(format, name: name, url: url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func write(toFile url: URL) throws {
        
        let exc = ExceptionWrapper()
        write(toFile: url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func saveFiles(url: URL) throws {

        let exc = ExceptionWrapper()
        saveFiles(url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }
}

@MainActor
extension DatasetteProxy {

    func insertTape(_ url: URL) throws {
        
        let exc = ExceptionWrapper()
        insertTape(url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func exportTape(_ url: URL) throws {
        
        let exc = ExceptionWrapper()
        exportTape(url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }
}

@MainActor
extension RetroShellProxy {

    func executeScript(url: URL) throws {
        
        let exc = ExceptionWrapper()
        executeScript(url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }
}

@MainActor
extension AnyFileProxy {

    func writeToFile(url: URL) throws {
        
        let exc = ExceptionWrapper()
        write(toFile: url, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }
}

//
// Other extensions
//

@MainActor
extension EmulatorProxy {

    func drive(_ nr: NSInteger) -> DriveProxy {
        
        switch nr {
            
        case DRIVE8: return drive8
        case DRIVE9: return drive9
        
        default:
            fatalError()
        }
    }

    func drive(_ item: NSButton!) -> DriveProxy {
        
        return drive(item.tag)
    }

    func drive(_ item: NSMenuItem!) -> DriveProxy {
        
        return drive(item.tag)
    }

    func image(data: UnsafeMutablePointer<UInt8>?, size: NSSize) -> NSImage {
        
        var bitmap = data
        let width = Int(size.width)
        let height = Int(size.height)
        
        let imageRep = NSBitmapImageRep(bitmapDataPlanes: &bitmap,
                                        pixelsWide: width,
                                        pixelsHigh: height,
                                        bitsPerSample: 8,
                                        samplesPerPixel: 4,
                                        hasAlpha: true,
                                        isPlanar: false,
                                        colorSpaceName: NSColorSpaceName.calibratedRGB,
                                        bytesPerRow: 4 * width,
                                        bitsPerPixel: 32)
        
        let image = NSImage(size: (imageRep?.size)!)
        image.addRepresentation(imageRep!)
        image.makeGlossy()
        
        return image
    }
}

@MainActor
extension KeyboardProxy {

    func isPressed(_ key: C64Key) -> Bool {

        return isPressed(key.nr)
    }
}

@MainActor
extension DriveProxy {

    static let ledGray = NSImage(named: "LEDgray")!
    static let ledGreen = NSImage(named: "LEDgreen")!
    static let ledRed = NSImage(named: "LEDred")!
    static let diskProt = NSImage(named: "diskTemplate")!
    static let diskProtGray = NSImage(named: "diskGrayTemplate")!
    static let diskUnprot = NSImage(named: "diskWritableTemplate")!
    static let diskUnprotGray = NSImage(named: "diskWritableGrayTemplate")!

    var greenLedImage: NSImage {        
        return config.switchedOn ? DriveProxy.ledGreen : DriveProxy.ledGray
    }

    var redLedImage: NSImage {
        return info.redLED ? DriveProxy.ledRed : DriveProxy.ledGray
    }

    var icon: NSImage {
        if info.hasProtectedDisk {
            return info.hasModifiedDisk ? DriveProxy.diskProtGray : DriveProxy.diskProt
        } else {
            return info.hasModifiedDisk ? DriveProxy.diskUnprotGray : DriveProxy.diskUnprot
        }
    }
}

@MainActor
extension RemoteManagerProxy {

    // A Wi-Fi symbol which reflects the server in the most notable state:
    // failed before pending, pending before connected, connected before off
    var icon: NSImage {

        let info = info
        let states = [ info.rshInfo, info.rpcInfo, info.promInfo,
                       info.mcpInfo ].map { $0.state }

        if states.contains(where: { $0 == .STOPPING || $0 == .INVALID }) {
            return Symbol.get(.serverFailed)
        }
        if states.contains(where: { $0 == .STARTING || $0 == .LISTENING }) {

            // Show a partially filled symbol
            return NSImage(systemSymbolName: "wifi", variableValue: 0.5,
                           accessibilityDescription: "Server listening")!
        }
        if states.contains(.CONNECTED) {
            return Symbol.get(.serverConnected)
        }
        return Symbol.get(.serverOff)
    }
}

extension RVMProxy {

    // The snapshots stored in the RVM, oldest first
    var snapshots: [RVMSnapshot] {

        var result: [RVMSnapshot] = []
        for nr in (0..<snapshotCount).reversed() {
            if let uuid = snapshotUuid(nr), let date = snapshotDate(nr), let url = snapshotUrl(nr) {
                result.append(RVMSnapshot(uuid: uuid, date: date, url: url, previewUrl: snapshotPreviewUrl(nr)))
            }
        }
        return result
    }

    // The screenshots stored in the RVM, oldest first
    var screenshots: [RVMScreenshot] {

        var result: [RVMScreenshot] = []
        for nr in (0..<screenshotCount).reversed() {
            if let uuid = screenshotUuid(nr), let date = screenshotDate(nr), let url = screenshotFileUrl(nr) {
                result.append(RVMScreenshot(uuid: uuid, date: date, url: url))
            }
        }
        return result
    }
}

//
// Helper types
//

// A screenshot stored in an RVM
struct RVMScreenshot {

    let uuid: String
    let date: Date
    let url: URL
}

// A snapshot stored in an RVM
struct RVMSnapshot {

    let uuid: String
    let date: Date
    let url: URL
    let previewUrl: URL?

    // Size of the snapshot file in bytes
    var size: Int { (try? url.resourceValues(forKeys: [.fileSizeKey]))?.fileSize ?? 0 }

    var previewImage: NSImage? { previewUrl.flatMap { NSImage(contentsOf: $0) } }
}

@MainActor
extension LogicAnalyzerProxy {

    func setBeamtrap(at addr: Int) throws {

        let exc = ExceptionWrapper()
        setBeamtrapAt(addr, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }

    func moveBeamtrap(to addr: Int) throws {

        let exc = ExceptionWrapper()
        moveBeamtrap(to: addr, exception: exc)
        if let _ = exc.fault { throw AppError(exc) }
    }
}
