// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class MediaManager {
    
    struct Option: OptionSet {
        
        let rawValue: Int
        
        static let force       = Option(rawValue: 1 << 0)
        static let remember    = Option(rawValue: 1 << 1)
        static let protect     = Option(rawValue: 1 << 2)
        static let reset       = Option(rawValue: 1 << 3)
        static let autostart   = Option(rawValue: 1 << 4)
        static let flash       = Option(rawValue: 1 << 5)
    }
    
    // References to other objects
    var mydocument: MyDocument!
    var emu: EmulatorProxy? { return mydocument.emu }
    var mycontroller: MyController { return mydocument.controller }
    var console: Console { return mycontroller.renderer.console }
    
    // References to menu outlets
    var drive8InsertRecent: NSMenuItem! { return myAppDelegate.drive8InsertRecent }
    var drive9InsertRecent: NSMenuItem! { return myAppDelegate.drive9InsertRecent }
    var drive8ExportRecent: NSMenuItem! { return myAppDelegate.drive8ExportRecent }
    var drive9ExportRecent: NSMenuItem! { return myAppDelegate.drive9ExportRecent }
    
    // Shared list of recently inserted tapes
    static var insertedTapes = UserDefaults.standard.recentFiles("Recent.Tapes") {
        didSet { UserDefaults.standard.setRecentFiles(insertedTapes, "Recent.Tapes") }
    }
    
    // Shared list of recently attached cartridges
    static var attachedCartridges = UserDefaults.standard.recentFiles("Recent.Cartridges") {
        didSet { UserDefaults.standard.setRecentFiles(attachedCartridges, "Recent.Cartridges") }
    }
    
    // Shared list of recently inserted floppy disks
    static var insertedFloppyDisks = UserDefaults.standard.recentFiles("Recent.FloppyDisks") {
        didSet { UserDefaults.standard.setRecentFiles(insertedFloppyDisks, "Recent.FloppyDisks") }
    }
    
    // Unshared list of recently exported floppy disks
    var exportedFloppyDisks: [[URL]] = [[URL]](repeating: [URL](), count: 2)
    
    //
    // Initializing
    //
    
    init(with document: MyDocument) {
        
        loginfo(.lifetime, "Creating media manager")
        self.mydocument = document
        
        initUrlMenus([drive8InsertRecent, drive9InsertRecent], count: 10,
                     action: #selector(MyController.insertRecentDiskAction(_:)),
                     clearAction: #selector(MyController.clearRecentlyInsertedDisksAction(_:)))
        initUrlMenus([drive8ExportRecent, drive9ExportRecent], count: 1,
                     action: #selector(MyController.exportRecentDiskAction(_:)))
    }
    
    func initUrlMenus(_ menus: [NSMenuItem], count: Int,
                      action: Selector?, clearAction: Selector? = nil) {
        
        for (index, menu) in menus.enumerated() {
            
            initUrlMenu(menu, count: count, tag: index, action: action, clearAction: clearAction)
        }
    }
    
    func initUrlMenu(_ menuItem: NSMenuItem, count: Int, tag: Int,
                     action: Selector?, clearAction: Selector? = nil) {
        
        let menu = menuItem.submenu!
        menu.removeAllItems()
        
        for index in 0..<count {
            
            let item = NSMenuItem(title: "\(index)", action: action, keyEquivalent: "")
            item.tag = tag << 16 | index
            menu.addItem(item)
        }
        
        if let clearAction = clearAction {
            
            menu.addItem(NSMenuItem.separator())
            menu.addItem(NSMenuItem(title: "Clear Menu", action: clearAction, keyEquivalent: ""))
        }
    }
    
    //
    // Handling lists of recently used URLs
    //
    
    static func noteRecentlyUsedURL(_ url: URL, to list: inout [URL], size: Int) {

        // Move the item to the beginning if it is already in the list
        list.removeAll { $0 == url }
        list.insert(url, at: 0)

        // Shorten the list if it is too large
        if list.count > size { list.removeLast(list.count - size) }
    }
    
    static func getRecentlyUsedURL(_ pos: Int, from list: [URL]) -> URL? {
        return (pos < list.count) ? list[pos] : nil
    }
    
    // Import URLs (shared among all emulator instances and drives)
    
    static func noteNewRecentlyInsertedTapeURL(_ url: URL) {
        noteRecentlyUsedURL(url, to: &insertedTapes, size: 10)
    }
    
    static func getRecentlyInsertedTapeURL(_ pos: Int) -> URL? {
        return getRecentlyUsedURL(pos, from: insertedTapes)
    }
    
    static func noteNewRecentlyAtachedCartridgeURL(_ url: URL) {
        noteRecentlyUsedURL(url, to: &attachedCartridges, size: 10)
    }
    
    static func getRecentlyAtachedCartridgeURL(_ pos: Int) -> URL? {
        return getRecentlyUsedURL(pos, from: attachedCartridges)
    }
    
    static func noteNewRecentlyInsertedDiskURL(_ url: URL) {
        noteRecentlyUsedURL(url, to: &insertedFloppyDisks, size: 10)
    }
    
    static func getRecentlyInsertedDiskURL(_ pos: Int) -> URL? {
        return getRecentlyUsedURL(pos, from: insertedFloppyDisks)
    }
    
    static func noteNewRecentlyUsedURL(_ url: URL) {
        
        switch url.pathExtension.uppercased() {
            
        case "D64", "T64", "G64", "PRG", "P00":
            noteNewRecentlyInsertedDiskURL(url)
            
        case "TAP":
            noteNewRecentlyInsertedTapeURL(url)
            
        case "CRT":
            noteNewRecentlyAtachedCartridgeURL(url)
            
        default:
            break
        }
    }
    
    // Export URLs (not shared)
    
    func noteNewRecentlyExportedDiskURL(_ url: URL, drive: Int) {
        
        precondition(drive == DRIVE8 || drive == DRIVE9)
        let n = drive == DRIVE8 ? 0 : 1
        MediaManager.noteRecentlyUsedURL(url, to: &exportedFloppyDisks[n], size: 1)
    }
    
    func getRecentlyExportedDiskURL(_ pos: Int, drive: Int) -> URL? {
        
        precondition(drive == DRIVE8 || drive == DRIVE9)
        let n = drive == DRIVE8 ? 0 : 1
        return MediaManager.getRecentlyUsedURL(pos, from: exportedFloppyDisks[n])
    }
    
    func clearRecentlyExportedDiskURLs(drive: Int) {
        
        precondition(drive == DRIVE8 || drive == DRIVE9)
        let n = drive == DRIVE8 ? 0 : 1
        exportedFloppyDisks[n] = [URL]()
    }

    func noteNewRecentlyOpenedURL(_ url: URL, type: FileType) {

        switch type {

        case .CRT:
            MediaManager.noteNewRecentlyAtachedCartridgeURL(url)
        case .T64, .P00, .PRG, .G64:
            MediaManager.noteNewRecentlyInsertedDiskURL(url)
        case .TAP:
            MediaManager.noteNewRecentlyInsertedTapeURL(url)
        default:
            break
        }
    }

    func noteNewRecentlyExportedURL(_ url: URL, nr: Int, type: FileType) {

        switch type {

        case .T64, .P00, .PRG, .G64:
            noteNewRecentlyExportedDiskURL(url, drive: nr)
        case .TAP:
            break
        default:
            break
        }
    }

    //
    // Workspaces, Snapshots, Scripts
    //

    func loadSnapshot(url: URL, options: [Option] = []) throws {
        
        loginfo(.media, "url = \(url)")
        try emu?.c64.loadSnapshot(url: url)
    }

    func runScript(url: URL, options: [Option] = []) throws {
        
        loginfo(.media, "url = \(url)")
        try emu?.retroShell.executeScript(url: url)
    }
    
        
    //
    // Opening media files
    //

    /* These functions insert or attach the medium the user has dropped or
     * selected. If it is an archive or a folder, the user is asked if it contains
     * several suitable files. The recently used lists remember the archive.
     */
    func open(disk url: URL, drive n: Int, options: [Option] = [.remember]) {

        open(url, suffixes: URL.diskSuffixes, options: options, failure: .cantInsert,
             note: MediaManager.noteNewRecentlyInsertedDiskURL) {
            try self.insertDisk(url: $0, drive: n, options: $1)
        }
    }

    func open(tape url: URL, options: [Option] = [.remember]) {

        open(url, suffixes: URL.tapeSuffixes, options: options, failure: .cantInsertTape,
             note: MediaManager.noteNewRecentlyInsertedTapeURL) {
            try self.insertTape(url: $0, options: $1)
        }
    }

    func open(cartridge url: URL, options: [Option] = [.remember, .reset]) {

        open(url, suffixes: URL.cartridgeSuffixes, options: options, failure: .cantAttach,
             note: MediaManager.noteNewRecentlyAtachedCartridgeURL) {
            try self.attachCartridge(url: $0, options: $1)
        }
    }

    func open(program url: URL, options: [Option] = []) {

        open(url, suffixes: URL.programSuffixes, options: options, failure: .cantOpen(url: url), note: { _ in }) {
            try self.flashFile(url: $0, options: $1)
        }
    }

    private func open(_ url: URL, suffixes: [String], options: [Option], failure: Failure,
                      note: @escaping @MainActor (URL) -> Void,
                      action: @escaping @MainActor (URL, [Option]) throws -> Void) {

        MediaArchive.open(url, suffixes: suffixes, window: mycontroller.window) { file in

            // Unpacked files vanish after use
            try action(file.url, file.isTemporary ? options.filter { $0 != .remember } : options)
            if file.isTemporary && options.contains(.remember) { note(file.origin) }

        } failure: { self.mycontroller.showAlert(failure, error: $0, async: true) }
    }

    //
    // Flash items
    //
    
    func flashFile(url: URL, options: [Option] = []) throws {
        
        loginfo(.media, "url = \(url)")
        
        guard let emu = emu else { return }
        try emu.flash(url: url)
        
        mycontroller.keyboard.type("run\n")
    }
    
    //
    // Floppy disks
    //

    func insertDisk(url: URL, drive n: Int, options: [Option] = [.remember]) throws {
        
        loginfo(.media, "url = \(url) n = \(n)")
        
        guard let emu = emu else { return }
        
        try emu.drive(n).insert(url: url, protected: options.contains(.protect))

        if options.contains(.remember) {
            MediaManager.noteNewRecentlyInsertedDiskURL(url)
        }
    }
    
    
    //
    // Tapes
    //

    func insertTape(url: URL, options: [Option] = [.remember]) throws {

        guard let emu = emu else { return }
        
        try emu.datasette.insertTape(url)
     
        if options.contains(.remember) {
            MediaManager.noteNewRecentlyInsertedTapeURL(url)
        }
                
        if options.contains(.autostart) {
            mycontroller.keyboard.type("LOAD\n")
            emu.datasette.pressPlay()
        }
    }
    
    
    //
    // Cartridges
    //
    
    func attachCartridge(url: URL, options: [Option] = [.remember, .reset]) throws {

        guard let emu = emu else { return }
        
        try emu.expansionport.attachCartridge(url, reset: options.contains(.reset))
     
        if options.contains(.remember) {
            MediaManager.noteNewRecentlyAtachedCartridgeURL(url)
        }
    }

    
    //
    // Wrapper for unspecified URLs
    //
    
    func process(url: URL) {
    
        do { try insertDisk(url: url, drive: DRIVE8); return } catch { }
        do { try attachCartridge(url: url); return } catch { }
        do { try insertTape(url: url); return } catch { }
        do { try loadSnapshot(url: url); return } catch { }
        do { try runScript(url: url); return } catch { }
    }
        
    //
    // Exporting disks
    //
    
    func export(drive id: Int, to url: URL) throws {
        
        loginfo(.media, "drive: \(id) to: \(url)")
        guard let drive = emu?.drive(id) else { return }

        try drive.write(toFile: url)
        
        emu?.putAsync(.DSK_MODIFIED, value: id)
    }
}
