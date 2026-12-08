// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import UniformTypeIdentifiers

extension UTType {

    static let rvm = UTType("de.dirkwhoffmann.rvm")!
    static let workspace = UTType("de.dirkwhoffmann.retro.vc64")!
    static let snapshot = UTType("de.dirkwhoffmann.retro.vcsnap")!
    static let retrosh = UTType("de.dirkwhoffmann.retro.retrosh")!
    static let d64 = UTType("public.retro.d64")!
    static let g64 = UTType("public.retro.g64")!
    static let t64 = UTType("public.retro.t64")!
    static let prg = UTType("public.retro.prg")!
    static let p00 = UTType("public.retro.p00")!
    static let crt = UTType("public.retro.crt")!
    static let tap = UTType("public.retro.tap")!
}

class MyDocument: NSDocument {

    // The window controller of this document
    var controller: MyController { return windowControllers.first as! MyController }

    var console: Console { return controller.renderer.console }
    var canvas: Canvas { return controller.renderer.canvas }
    var pref: Preferences { return myAppDelegate.pref }

    // Optional media URL provided on app launch
    var launchURL: URL?

    // The media manager for this document
    var mm: MediaManager!

    // Gateway to the core emulator
    var emu: EmulatorProxy?

    /* The RVM this document is stored in (nil if it has not been saved yet).
     * The core owns the RVM. This is a copy of its details, which is updated
     * whenever the core has written the RVM or switched to another one (see
     * refreshRVM). Before the emulator runs, it describes the RVM the document
     * has been opened from (see read and loadRVM).
     */
    private(set) var rvm: RVMProxy?

    // Resumed when the core has finished saving the machine (see save(to:))
    private var hibernated: CheckedContinuation<AppError?, Never>?

    /* Unsaved changes are recorded once the machine has been set up (see
     * setupDidFinish). What happens before belongs to the setup.
     */
    private var tracksChanges = false

    /* Set while the document loads its RVM. The workspace that arrives next
     * is the stored one, not a change (see workspaceDidLoad).
     */
    private var loadingRVM = false

    // The maximum number of snapshots an RVM keeps
    static var maxSnapshots: Int { C64Proxy.maxSnapshots }

    // The snapshots stored in the RVM, oldest first
    var snapshots: [RVMSnapshot] { rvm?.snapshots ?? [] }

    //
    // Initializing
    //

    override init() {

        loginfo(.lifetime)

        super.init()

        // Check for Metal support
        if MTLCreateSystemDefaultDevice() == nil {

            showAlert(.noMetalSupport)
            NSApp.terminate(self)
            return
        }

        // Create the media manager
        mm = MediaManager(with: self)

        // Register all GUI related user defaults
        EmulatorProxy.defaults.registerUserDefaults()

        // Load the user default settings
        EmulatorProxy.defaults.load()

        // Locate the Roms the emulator installs at startup
        UserDefaults.setupRomLibrary()

        // Create an emulator instance
        emu = EmulatorProxy()
    }

    override class var autosavesInPlace: Bool {

        return false
    }

    override open func makeWindowControllers() {

        loginfo(.lifetime)

        let controller = MyController(windowNibName: "MyDocument")
        self.addWindowController(controller)
    }

    override func canClose(withDelegate delegate: Any,
                           shouldClose shouldCloseSelector: Selector?,
                           contextInfo: UnsafeMutableRawPointer?) {

        // Skip the "save changes?" sheet if the user opted out of it
        if pref.closeWithoutAsking { updateChangeCount(.changeCleared) }

        super.canClose(withDelegate: delegate,
                       shouldClose: shouldCloseSelector,
                       contextInfo: contextInfo)
    }

    func shutDown() {

        loginfo(.shutdown, "Remove proxy...")

        emu?.kill()
        emu = nil

        loginfo(.shutdown, "Done")
    }

    //
    // Loading
    //

    override open func read(from url: URL, ofType typeName: String) throws {

        loginfo(.media)

        /* Only RVMs are opened as documents. The workspace is loaded once
         * the emulator has powered up (see MyController).
         */
        if typeName == UTType.rvm.identifier {

            do {
                let opened = try RVMProxy.open(url: url)

                // Documents are read on the main thread (concurrent reading is not enabled)
                MainActor.assumeIsolated { rvm = opened }

            } catch let error as AppError {
                throw NSError(error: error)
            }
        }
    }

    override open func revert(toContentsOf url: URL, ofType typeName: String) throws {

        loginfo(.media)

        do {
            try loadRVM(url: url)

        } catch let error as AppError {

            throw NSError(error: error)
        }
    }

    //
    // Saving
    //

    /* Save (from the menu or the "save changes?" sheet) can't write into a
     * read-only RVM. Ask for a new location instead, as Save As does.
     */
    override func save(withDelegate delegate: Any?,
                       didSave didSaveSelector: Selector?,
                       contextInfo: UnsafeMutableRawPointer?) {

        if rvm?.isReadOnly == true {
            runModalSavePanel(for: .saveAsOperation,
                              delegate: delegate,
                              didSave: didSaveSelector,
                              contextInfo: contextInfo)
        } else {
            super.save(withDelegate: delegate,
                       didSave: didSaveSelector,
                       contextInfo: contextInfo)
        }
    }

    override func save(to url: URL, ofType typeName: String, for saveOperation: NSDocument.SaveOperationType) async throws {

        loginfo(.media, "url = \(url)")

        guard typeName == UTType.rvm.identifier, let emu = emu else { return }

        do {
            // A copy would leave the document's RVM behind, which the core can't do
            if saveOperation == .saveToOperation {
                throw AppError(what: "The machine can't be saved to a copy. Use Save As instead.")
            }

            /* If the destination is the machine's RVM, the core writes into
             * it. Otherwise (first save, Save As), it creates a new RVM, takes
             * the snapshots and screenshots along, and switches to it. The
             * core refuses to replace an existing item. The save panel has
             * asked the user already, so move the item to the trash first.
             */
            let current = emu.c64.rvm.map { MyDocument.sameItem($0.url, url) } ?? false
            if !current && FileManager.default.fileExists(atPath: url.path) {
                try FileManager.default.trashItem(at: url, resultingItemURL: nil)
            }

            // The emulator thread does the work and reports completion
            let error = await withCheckedContinuation { (continuation: CheckedContinuation<AppError?, Never>) in
                hibernated = continuation
                emu.c64.saveVmAsAsync(url)
            }
            if let error = error { throw error }

        } catch let error as AppError {
            throw NSError(error: error)
        }

        /* Let Cocoa do its bookkeeping (file URL and file identity,
         * modification date, change count, title). Its write step is
         * skipped, as the RVM has been written already (see writeSafely).
         */
        try await super.save(to: url, ofType: typeName, for: saveOperation)
    }

    // Checks if two URLs refer to the same item on disk
    private static func sameItem(_ a: URL, _ b: URL) -> Bool {

        if a.standardizedFileURL == b.standardizedFileURL { return true }

        let key: Set<URLResourceKey> = [.fileResourceIdentifierKey]
        guard let idA = try? a.resourceValues(forKeys: key).fileResourceIdentifier,
              let idB = try? b.resourceValues(forKeys: key).fileResourceIdentifier else { return false }
        return idA.isEqual(idB)
    }

    // The core writes RVMs in place (see save(to:ofType:for:))
    override func writeSafely(to url: URL, ofType typeName: String, for saveOperation: NSDocument.SaveOperationType) throws {

    }

    // Called by the controller when the core has finished saving the machine
    func hibernateDidFinish(error: AppError?) {

        hibernated?.resume(returning: error)
        hibernated = nil
    }

    /* Called by the controller when the core has switched to another RVM.
     * This happens when the document is saved under a new name and when an
     * RVM is loaded or saved in RetroShell. The document follows the core.
     */
    func rvmDidChange() {

        if let url = emu?.c64.rvm?.url, fileURL.map({ !MyDocument.sameItem($0, url) }) ?? true {
            fileURL = url
        }
        refreshRVM()
    }

    //
    // Tracking unsaved changes
    //

    /* Records a change of the machine that a save would store: a setting of
     * the workspace, a disk, tape, or cartridge inserted or removed, a disk
     * written, a ROM, and so on. Only Save, Revert, and loading the
     * document's RVM undo this.
     */
    func noteChange() {

        guard tracksChanges, !pref.closeWithoutAsking, !isDocumentEdited else { return }
        updateChangeCount(.changeDone)
    }

    // Called by the controller when the machine has been set up and powered on
    func setupDidFinish() {

        if tracksChanges { return }
        tracksChanges = true
        updateChangeCount(.changeCleared)
    }

    /* Called by the controller when a workspace script has run. The RVM the
     * document loads leaves it unchanged. Any other workspace (an import, or
     * one loaded in RetroShell) is a change.
     */
    func workspaceDidLoad() {

        if loadingRVM {
            loadingRVM = false
            updateChangeCount(.changeCleared)
        } else {
            noteChange()
        }
    }

    //
    // Handling workspaces
    //

    // Loads the RVM the document has been opened from (see read)
    func loadRVM() throws {

        if let url = rvm?.url { try loadRVM(url: url) }
    }

    /* Loads an RVM, which becomes the machine's RVM. The core runs the
     * RVM's startup script after the workspace script.
     */
    private func loadRVM(url: URL) throws {

        loadingRVM = true
        do { try emu?.c64.loadVm(url: url) } catch { loadingRVM = false; throw error }
        refreshRVM()
        if let rvm = rvm { noteMediaFiles(in: rvm.workspaceUrl) }
    }

    /* Rereads the details of the machine's RVM from the core. Called when
     * the core has written the RVM (RVM_UPDATED), and right after the
     * document has asked the core to write it, so that the caller sees the
     * result at once.
     */
    func refreshRVM() {

        rvm = emu?.c64.rvm

        // Cocoa would take the write for a change made by another application
        // and warn on the next save
        if let url = fileURL {
            fileModificationDate = (try? url.resourceValues(forKeys: [.contentModificationDateKey]))?.contentModificationDate
        }
    }

    // Imports a workspace bundle (.vc64) into this document
    func importWorkspace(url: URL) throws {

        // The imported machine is not stored in this document yet (see workspaceDidLoad)
        try emu?.c64.loadWorkspace(url: url)
        noteMediaFiles(in: url)
    }

    // Adds the media files of a workspace folder to the recently used lists
    private func noteMediaFiles(in folder: URL) {

        let supportedTypes: [String : FileType] =
        ["g64": .G64, "crt": .CRT, "tap": .TAP]
        let exclude = ["drive8", "drive9", "basic", "kernal", "char", "vc1541"]

        guard let contents = try? FileManager.default.contentsOfDirectory(at: folder, includingPropertiesForKeys: nil) else { return }
        for file in contents {
            if !exclude.contains(file.deletingPathExtension().lastPathComponent) {
                if let type = supportedTypes[file.pathExtension.lowercased()] {
                    mm.noteNewRecentlyOpenedURL(file, type: type)
                }
            }
        }
    }

    //
    // Handling snapshots
    //

    func processSnapshotFile(url: URL) throws {

        try emu?.c64.loadSnapshot(url: url)
    }

    /* Snapshots and screenshots are stored in the RVM. Returns false and
     * tells the user why if this machine has none (or none it may write to).
     * 'items' names what is stored (e.g., "snapshots").
     */
    func checkRVM(writable: Bool, for items: String) -> Bool {

        if rvm == nil {

            showAlert(.noRVM, what: "\(items.capitalized) are stored in the virtual machine file. " +
                      "Save the machine first.")
            return false
        }
        if writable && rvm!.isReadOnly {

            showAlert(.noRVM, what: "\(items.capitalized) are stored in the virtual machine file, " +
                      "which is read-only. Save the machine under a new name to get a " +
                      "file that can store \(items).")
            return false
        }
        return true
    }

    // Saves a snapshot into the RVM. The emulator thread does the work.
    func takeSnapshot() {

        guard checkRVM(writable: true, for: "snapshots"), let emu = emu else { return }

        // A full RVM loses its oldest snapshot. Ask first if the preferences say so.
        if snapshots.count >= MyDocument.maxSnapshots && !pref.snapshotAutoDelete {

            showAlert(.cantSaveSnapshot, what: "The snapshot storage is full. " +
                      "Delete snapshots in the snapshot browser or enable " +
                      "auto-deletion in the settings.")
            return
        }

        // The emulator thread does the work and reports completion (see snapshotDidSave)
        emu.c64.saveSnapshotAsync(pref.snapshotCompressor)
    }

    // Called by the controller when the core has finished saving a snapshot
    func snapshotDidSave(error: AppError?) {

        // Every snapshot that goes into the RVM counts, wherever it comes from
        if let error = error {
            showAlert(.cantSaveSnapshot, what: error.what, async: true)
        } else {
            controller.renderer.flash()
        }

        controller.toolbar.validateVisibleItems()
    }

    // Deletes a snapshot from the RVM
    func removeSnapshot(_ snapshot: RVMSnapshot) throws {

        guard let emu = emu else { return }

        defer { refreshRVM() }
        try emu.c64.removeSnapshot(uuid: snapshot.uuid)
    }

    func restoreSnapshot(_ snapshot: RVMSnapshot) throws {

        try emu?.c64.loadSnapshot(url: snapshot.url)
    }

    //
    // Handling screenshots
    //

    // The screenshots stored in the RVM, oldest first
    var screenshots: [RVMScreenshot] { rvm?.screenshots ?? [] }

    // Saves a screenshot into the RVM
    func saveScreenshot(_ screenshot: Screenshot) throws {

        guard rvm != nil, let emu = emu else { return }
        guard let data = screenshot.data else { throw AppError(what: "Failed to encode the screenshot.") }

        defer { refreshRVM() }
        screenshot.uuid = try emu.c64.saveScreenshot(data: data, extension: screenshot.fileExtension)
    }

    // Deletes a screenshot from the RVM
    func removeScreenshot(uuid: String) throws {

        guard rvm != nil, let emu = emu else { return }

        defer { refreshRVM() }
        try emu.c64.removeScreenshot(uuid: uuid)
    }

    //
    // Handling scripts
    //

    func processScriptFile(url: URL, force: Bool = false) throws {

        try console.runScript(url: url)
    }
}
