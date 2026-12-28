// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

extension MyController: NSMenuItemValidation {
    
    open func validateMenuItem(_ item: NSMenuItem) -> Bool {
        
        guard let emu = emu else { return true }
        
        let info = emu.info
        let powered = info.powered
        let running = info.running
        
        var driveID: Int { return item.tag }
        var drive: DriveProxy { return emu.drive(driveID) }
        
        func validateURLlist(_ list: [URL], image: NSImage) {
            
            let slot = item.tag & 0xFF

            if let url = MediaManager.getRecentlyUsedURL(slot, from: list) {
                item.title = url.lastPathComponent
                item.isHidden = false
                item.image = image
            } else {
                item.title = ""
                item.isHidden = true
                item.image = nil
            }            
        }
        
        switch item.action {

            //
            // Edit menu
            //

        case #selector(MyController.grabMouseAction(_:)):
            // A disabled item ignores its hotkey
            item.keyEquivalent = pref.mouseHotkeyCharacter
            item.title = metal.gotMouse ? "Release Mouse" : "Capture Mouse"
            return metal.gotMouse ? pref.releaseMouseByPressing : pref.retainMouseByPressing
            
        case #selector(MyController.stopAndGoAction(_:)):
            item.title = running ? "Pause" : "Continue"
            return true
            
        case #selector(MyController.powerAction(_:)):
            item.title = powered ? "Power Off" : "Power On"
            return true

            //
            // View menu
            //

        case #selector(MyController.toggleStatusBarAction(_:)):
            item.title = statusBar ? "Hide Status Bar" : "Show Status Bar"
            return true

            //
            // Keyboard menu
            //

        case #selector(MyController.mapCapsLockWarpAction(_:)):
            item.state = myAppDelegate.mapCapsLockWarp ? .on : .off
            return true
        case #selector(MyController.shiftLockAction(_:)):
            item.state = emu.keyboard.isPressed(.shiftLock) ? .on : .off
            return true

            //
            // Drive menus
            //

        case #selector(MyController.insertRecentDiskAction(_:)):
            validateURLlist(MediaManager.insertedFloppyDisks, image: smallDisk)
            return true

        case #selector(MyController.addIncludedDisksAction(_:)),
            #selector(MyController.addIncludedTapesAction(_:)),
            #selector(MyController.addIncludedCartridgesAction(_:)):
            return mydocument.rvm?.isReadOnly == false

        case #selector(MyController.includedDisksDummyAction(_:)):
            return updateIncludedMedia(item, files: mediaFolder?.files(URL.diskSuffixes) ?? [], image: smallDisk,
                                       insert: #selector(MyController.insertIncludedDiskAction(_:)),
                                       add: #selector(MyController.addIncludedDisksAction(_:)))

        case #selector(MyController.ejectDiskAction(_:)),
            #selector(MyController.exportDiskAction(_:)),
            #selector(MyController.inspectDiskAction(_:)):
            return drive.info.hasDisk
            
        case #selector(MyController.exportRecentDiskDummyAction8(_:)):
            let empty = mm.getRecentlyExportedDiskURL(0, drive: DRIVE8) == nil
            return emu.drive8.info.hasDisk && !empty
            
        case #selector(MyController.exportRecentDiskDummyAction9(_:)):
            let empty = mm.getRecentlyExportedDiskURL(0, drive: DRIVE9) == nil
            return emu.drive9.info.hasDisk && !empty
            
        case #selector(MyController.exportRecentDiskAction(_:)):
            validateURLlist(mm.exportedFloppyDisks[item.tag >> 16], image: smallDisk)
            return true

        case #selector(MyController.writeProtectAction(_:)):
            item.state = drive.info.hasProtectedDisk ? .on : .off
            return drive.info.hasDisk
            
        case #selector(MyController.drivePowerAction(_:)):
            item.title = drive.config.switchedOn ? "Switch off" : "Switch on"
            return true

            //
            // Datasette menu
            //

        case #selector(MyController.insertRecentTapeAction(_:)):
            validateURLlist(MediaManager.insertedTapes, image: smallTape)
            return true

        case #selector(MyController.includedTapesDummyAction(_:)):
            return updateIncludedMedia(item, files: mediaFolder?.files(URL.tapeSuffixes) ?? [], image: smallTape,
                                       insert: #selector(MyController.insertIncludedTapeAction(_:)),
                                       add: #selector(MyController.addIncludedTapesAction(_:)))

        case #selector(MyController.ejectTapeAction(_:)):
            return emu.datasette.info.hasTape

        case #selector(MyController.exportTapeAction(_:)):
            return emu.datasette.info.hasTape

        case #selector(MyController.playOrStopAction(_:)):
            item.title = emu.datasette.info.playKey ? "Press Stop Key" : "Press Play On Tape"
            return emu.datasette.info.hasTape
            
        case #selector(MyController.rewindAction(_:)):
            return emu.datasette.info.hasTape

            //
            // Cartridge menu
            //

        case #selector(MyController.attachRecentCartridgeAction(_:)):
            validateURLlist(MediaManager.attachedCartridges, image: smallCart)
            return true

        case #selector(MyController.includedCartridgesDummyAction(_:)):
            return updateIncludedMedia(item, files: mediaFolder?.files(URL.cartridgeSuffixes) ?? [], image: smallCart,
                                       insert: #selector(MyController.insertIncludedCartridgeAction(_:)),
                                       add: #selector(MyController.addIncludedCartridgesAction(_:)))

        case #selector(MyController.attachReuDummyAction(_:)):
            item.state = (emu.expansionport.traits.type == .REU) ? .on : .off
            
        case #selector(MyController.attachReuAction(_:)):
            item.state = (emu.expansionport.traits.type == .REU &&
                          emu.expansionport.traits.memory == item.tag * 1024) ? .on : .off
            
        case #selector(MyController.attachGeoRamDummyAction(_:)):
            item.state = (emu.expansionport.traits.type == .GEO_RAM) ? .on : .off
            
        case #selector(MyController.attachGeoRamAction(_:)):
            item.state = (emu.expansionport.traits.type == .GEO_RAM &&
                          emu.expansionport.traits.memory == item.tag * 1024) ? .on : .off
            
        case #selector(MyController.attachIsepicAction(_:)):
            item.state = (emu.expansionport.traits.type == .ISEPIC) ? .on : .off
            
        case #selector(MyController.detachCartridgeAction(_:)):
            return emu.expansionport.cartridgeAttached()

        case #selector(MyController.exportCartridgeAction(_:)):
            return emu.expansionport.cartridgeAttached()

        case #selector(MyController.inspectCartridgeAction(_:)):
            return emu.expansionport.cartridgeAttached()
            
        case #selector(MyController.pressButtonDummyAction(_:)):
            return emu.expansionport.traits.buttons > 0
            
        case #selector(MyController.pressCartridgeButton1Action(_:)):
            let title = String(charptr: emu.expansionport.traits.button1)
            item.title = title ?? ""
            item.isHidden = title == nil
            return title != nil
            
        case #selector(MyController.pressCartridgeButton2Action(_:)):
            let title = String(charptr: emu.expansionport.traits.button2)
            item.title = title ?? ""
            item.isHidden = title == nil
            return title != nil
            
        case #selector(MyController.setSwitchDummyAction(_:)):
            return emu.expansionport.traits.switches > 0
            
        case #selector(MyController.setSwitchNeutralAction(_:)):
            let title = String(charptr: emu.expansionport.traits.switchNeutral)
            item.title = title ?? ""
            item.isHidden = title == nil
            item.state = emu.expansionport.info.switchPos == 0 ? .on : .off
            return title != nil
            
        case #selector(MyController.setSwitchLeftAction(_:)):
            let title = String(charptr: emu.expansionport.traits.switchLeft)
            item.title = title ?? ""
            item.isHidden = title == nil
            item.state = emu.expansionport.info.switchPos < 0 ? .on : .off
            return title != nil
            
        case #selector(MyController.setSwitchRightAction(_:)):
            let title = String(charptr: emu.expansionport.traits.switchRight)
            item.title = title ?? ""
            item.isHidden = title == nil
            item.state = emu.expansionport.info.switchPos > 0 ? .on : .off
            return title != nil
            
        default:
            break
        }
        
        return true
    }
    
    func hideOrShowDriveMenus() {
        
        myAppDelegate.drive8Menu.isHidden = !config.drive8Connected
        myAppDelegate.drive9Menu.isHidden = !config.drive9Connected
        myAppDelegate.datasetteMenu.isHidden = !config.datasetteConnected
    }
    
    //
    // Action methods (App menu)
    //
    
    @IBAction func settingsAction(_ sender: Any?) {
        
        if myAppDelegate.settingsController == nil {
            
            let sb = NSStoryboard(name: "Settings", bundle: nil)
            let id = "SettingsWindowController"
            
            myAppDelegate.settingsController =
            sb.instantiateController(withIdentifier: id) as? SettingsWindowController
        }
        
        if let sc = myAppDelegate.settingsController {
            
            sc.window?.level = .floating
            sc.showWindow(self)
            sc.window?.makeKeyAndOrderFront(nil)
            NSApp.activate(ignoringOtherApps: true)
        }
    }
    
    @IBAction func factorySettingsAction(_ sender: Any!) {
        
        let defaults = EmulatorProxy.defaults!
        
        // Power off the emulator if the user doesn't object
        if !askToPowerOff() { return }
        
        // Reset settings
        defaults.removeAll()
        defaults.save()
        
        // Apply new settings
        config.applyUserDefaults()
        pref.applyUserDefaults()
    }
    
    @IBAction func importScriptAction(_ sender: Any!) {
                     
        myOpenPanel.configure(types: [ .retrosh ], prompt: "Import")
        myOpenPanel.open(for: window, { result in
            
            if result == .OK, let url = self.myOpenPanel.url {
                
                do {
                    try self.mydocument.processScriptFile(url: url)
                } catch {
                    self.showAlert(.cantOpen(url: url), error: error, async: true)
                }
            }
        })
    }

    @IBAction func importWorkspaceAction(_ sender: Any!) {

        myOpenPanel.configure(types: [ .workspace ], prompt: "Import")
        myOpenPanel.open(for: window, { result in

            if result == .OK, let url = self.myOpenPanel.url {

                do {
                    try self.mydocument.importWorkspace(url: url)
                } catch {
                    self.showAlert(.cantOpen(url: url), error: error, async: true)
                }
            }
        })
    }

    //
    // Action methods (Machine menu)
    //
    
    @IBAction func inspectorAction(_ sender: Any!) {

        let tag = (sender as? NSMenuItem)?.tag ?? 0
        openInspector(panel: Inspector.Panel(rawValue: tag) ?? .cpu)
    }

    // Opens an inspector window or brings it to front if it is already open
    func openInspector(panel: Inspector.Panel) {

        if let inspector = inspectors.first(where: { $0.displayedPanel == panel }) {

            inspector.showWindow(self)
            return
        }

        if let inspector = panel.makeInspector(with: self) {

            inspectors.append(inspector)
            inspector.showAsWindow()
        }
    }
    
    func addDashboard(type: PanelType = .Combined) {
        
        let count = dashboards.count
        
        // Allow 24 dashboards at a time
        if count < 24 {
            
            let myStoryboard = NSStoryboard(name: "Dashboard", bundle: nil)
            
            if let newDashboard = myStoryboard.instantiateController(withIdentifier: "MyWindowController") as? Dashboard {
                
                dashboards.append(newDashboard)
                newDashboard.setController(self)
                newDashboard.showWindow(self)
                newDashboard.viewController?.type = type
                return
            }
        }
        
        NSSound.beep();
    }
    
    @IBAction func dashboardAction(_ sender: Any!) {
        
        if dashboards.isEmpty {
            addDashboard()
        } else {
            dashboards[0].showWindow(self)
        }
    }
    
    @IBAction func consoleAction(_ sender: Any!) {
        
        if renderer.console.isVisible {
            renderer.console.close(delay: 0.25)
        } else {
            renderer.console.open(delay: 0.25)
        }
    }
    
    @IBAction func takeSnapshotAction(_ sender: Any!) {
        
        // The flash comes when the snapshot has been saved (see snapshotDidSave)
        mydocument.takeSnapshot()
    }
    
    @IBAction func restoreSnapshotAction(_ sender: Any!) {
        
        guard mydocument.checkRVM(writable: false, for: "snapshots") else { return }

        do {
            try restoreLatestSnapshot()
        } catch {
            showAlert(.cantRestore, error: error)
        }
    }
    
    @IBAction func browseSnapshotsAction(_ sender: Any!) {
        
        guard mydocument.checkRVM(writable: false, for: "snapshots") else { return }

        if snapshotBrowser == nil {
            snapshotBrowser = SnapshotViewer(with: self, nibName: "SnapshotViewer")
        }
        snapshotBrowser?.showAsSheet()
    }
    
    @IBAction func loadSnapshotAction(_ sender: Any!) {
        
        myOpenPanel.configure(types: [ .snapshot ], prompt: "Restore")
        myOpenPanel.open(for: window, { result in
            
            if result == .OK, let url = self.myOpenPanel.url {

                do {
                    try self.emu?.c64.loadSnapshot(url: url)
                } catch {
                    self.showAlert(.cantOpen(url: url), error: error, async: true)
                }
            }
        })
    }

    @IBAction func saveSnapshotAction(_ sender: Any!) {

        mySavePanel.configure(types: [ .snapshot ],
                              prompt: "Export",
                              title: "Export",
                              nameFieldLabel: "Export As:",
                              nameFieldStringValue: "Untitled.vcsnap")

        mySavePanel.open(for: window, { result in

            if result == .OK, let url = self.mySavePanel.url {

                do {
                    try self.emu?.c64.saveSnapshot(url: url, compressor: self.pref.snapshotCompressor)
                } catch {
                    self.showAlert(.cantExport(url: url), error: error, async: true)
                }
            }
        })
    }

    @IBAction func takeScreenshotAction(_ sender: Any!) {
        
        guard mydocument.checkRVM(writable: true, for: "screenshots") else { return }

        // Take screenshot
        guard let screen = renderer.canvas.screenshot(source: pref.screenshotSource,
                                                      cutout: pref.screenshotCutout,
                                                      width: pref.screenshotWidth,
                                                      height: pref.screenshotHeight) else {
            
            warn("Failed to create screenshot")
            return
        }
        
        // Convert to Screenshot object
        let screenshot = Screenshot(screen: screen, format: pref.screenshotFormat)
        
        // Save into the RVM
        do {
            try mydocument.saveScreenshot(screenshot)
        } catch {
            showAlert(.cantSaveScreenshot, error: error)
        }
        
        // Create a visual effect
        // renderer.flash()
    }
    
    @IBAction func browseScreenshotsAction(_ sender: Any!) {
        
        guard mydocument.checkRVM(writable: false, for: "screenshots") else { return }

        if screenshotBrowser == nil {
            screenshotBrowser = ScreenshotViewer(with: self, nibName: "ScreenshotViewer")
        }
        screenshotBrowser?.showAsSheet()
     }
     
     
    //
    // Action methods (Edit menu)
    //
    
    @IBAction func paste(_ sender: Any!) {
        
        let pasteBoard = NSPasteboard.general
        guard let text = pasteBoard.string(forType: .string) else {
            
            warn("Cannot paste. No text in pasteboard")
            return
        }
        
        keyboard.type(text)
    }
    
    @IBAction func grabMouseAction(_ sender: Any!) {
        
        metal.gotMouse ? metal.releaseMouse() : metal.retainMouse()
    }
    
    @IBAction func pauseAction(_ sender: Any!) {
        
        if let emu = emu {
            if emu.running { emu.pauseAsync() }
        }
    }
    
    @IBAction func continueAction(_ sender: Any!) {
        
        if let emu = emu {
            if emu.paused { try? emu.runAsync() }
        }
    }
    
    @IBAction func stopAndGoAction(_ sender: Any!) {
        
        if let emu = emu {
            if emu.running { emu.pauseAsync() } else { try? emu.runAsync() }
        }
    }
    
    @IBAction func stepIntoAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.stepInto()
        }
    }
    
    @IBAction func stepOverAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.stepOver()
        }
    }
    
    @IBAction func finishLineAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.finishLine()
        }
    }
    
    @IBAction func finishFrameAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.finishFrame()
        }
    }
    
    @IBAction func resetAction(_ sender: Any!) {
        
        if let emu = emu {
            
            emu.hardResetAsync()
            try? emu.runAsync()
        }
    }
    
    @IBAction func softResetAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.softResetAsync()
        }
    }
    
    @IBAction func powerAction(_ sender: Any!) {
        
        if let emu = emu {
            
            if emu.poweredOn {
                
                emu.powerOffAsync()
                
            } else {
                
                do {
                    try emu.runAsync()
                } catch {
                    showAlert(.cantRun, error: error)
                }
            }
        }
    }
    
    @IBAction func brkAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.putAsync(.CPU_BRK)
        }
    }
    
    //
    // Action methods (View menu)
    //
        
    @IBAction
    func toggleStatusBarAction(_ sender: Any!) {
        
        showStatusBar(!statusBar)
    }
    
    //
    // Action methods (Keyboard menu)
    //
    
    @IBAction func stickyKeyboardAction(_ sender: Any!) {
        
        if virtualKeyboard == nil {
            virtualKeyboard = VirtualKeyboardController.make(parent: self)
        }
        if virtualKeyboard?.window?.isVisible == true {
            loginfo(.lifetime, "Virtual keyboard already open")
        } else {
            loginfo(.lifetime, "Opeining virtual keyboard as a window")
        }
        
        virtualKeyboard?.showAsWindow()
     }
    
    @IBAction func mapCapsLockWarpAction(_ sender: NSMenuItem!) {
        
        myAppDelegate.mapCapsLockWarp = !myAppDelegate.mapCapsLockWarp
        refreshStatusBar()
    }
    
    @IBAction func clearKeyboardMatrixAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.keyboard.releaseAll()
        }
    }
    
    // -----------------------------------------------------------------
    @IBAction func pressAction(_ sender: NSMenuItem!) {
        
        keyboard.pressKey(key: C64Key(sender.tag), duration: 0.08)
        virtualKeyboard?.refresh()
        DispatchQueue.main.asyncAfter(deadline: .now() + 0.25) {
            self.virtualKeyboard?.refresh()
        }
    }
    
    @IBAction func pressWithShiftAction(_ sender: NSMenuItem!) {
        
        keyboard.pressKeyCombination(key1: C64Key(sender.tag), key2: C64Key.shift, duration: 0.08)
        virtualKeyboard?.refresh()
        DispatchQueue.main.asyncAfter(deadline: .now() + 0.25) {
            self.virtualKeyboard?.refresh()
        }
    }
    
    @IBAction func pressRunstopRestoreAction(_ sender: Any!) {
        
        keyboard.pressKeyCombination(key1: C64Key.runStop, key2: C64Key.restore, duration: 0.08)
        virtualKeyboard?.refresh()
        DispatchQueue.main.asyncAfter(deadline: .now() + 0.25) {
            self.virtualKeyboard?.refresh()
        }
    }
    
    @IBAction func runstopAction(_ sender: Any!) {
        keyboard.pressKey(key: C64Key.runStop, duration: 0.08)
    }
    
    @IBAction func restoreAction(_ sender: Any!) {
        keyboard.pressKey(key: C64Key.restore, duration: 0.08)
    }
    
    @IBAction func commodoreKeyAction(_ sender: Any!) {
        keyboard.pressKey(key: C64Key.commodore, duration: 0.08)
    }
    
    @IBAction func clearKeyAction(_ sender: Any!) {
        keyboard.pressKeyCombination(key1: C64Key.home, key2: C64Key.shift, duration: 0.08)
    }
    
    @IBAction func homeKeyAction(_ sender: Any!) {
        keyboard.pressKey(key: C64Key.home, duration: 0.08)
    }
    
    @IBAction func insertKeyAction(_ sender: Any!) {
        keyboard.pressKeyCombination(key1: C64Key.delete, key2: C64Key.shift, duration: 0.08)
    }
    
    @IBAction func deleteKeyAction(_ sender: Any!) {
        keyboard.pressKey(key: C64Key.delete, duration: 0.08)
    }
    
    @IBAction func leftarrowKeyAction(_ sender: Any!) {
        keyboard.pressKey(key: C64Key.leftArrow, duration: 0.08)
    }
    
    @IBAction func shiftLockAction(_ sender: Any!) {
        
        undoManager?.registerUndo(withTarget: self) { targetSelf in
            targetSelf.shiftLockAction(sender)
        }
        keyboard.toggleKey(key: C64Key.shiftLock)
    }
    
    // -----------------------------------------------------------------
    @IBAction func loadDirectoryAction(_ sender: Any!) {
        keyboard.type("load \"$\",8:\n")
    }
    @IBAction func listAction(_ sender: Any!) {
        keyboard.type("list:\n")
    }
    @IBAction func loadFirstFileAction(_ sender: Any!) {
        keyboard.type("load \"*\",8,1:\n")
    }
    @IBAction func runProgramAction(_ sender: Any!) {
        keyboard.type("run:")
    }
    @IBAction func formatDiskAction(_ sender: Any!) {
        keyboard.type("open 1,8,15,\"n:test, id\": close 1\n:")
    }
    
    //
    // Action methods (Drive menu)
    //
    
    @IBAction func newDiskAction(_ sender: NSMenuItem!) {
        
        if let emu = emu {
            
            let drive = emu.drive(sender)
            
            // Ask the user if a modified hard drive should be detached
            if !proceedWithUnsavedFloppyDisk(drive: drive) { return }
            
            let panel = DiskCreator(with: self, nibName: "DiskCreator")
            panel?.showSheet(forDrive: drive.info.id)
            
            mm.clearRecentlyExportedDiskURLs(drive: drive.info.id)
        }
    }
    
    @IBAction func insertDiskAction(_ sender: NSMenuItem!) {
        
        if let emu = emu {
            
            let id = sender.tag
            let drive = emu.drive(sender)
            
            // Ask user to continue if the current disk contains modified data
            if !proceedWithUnsavedFloppyDisk(drive: drive) { return }
            
            myOpenPanel.configure(types: [ .t64, .prg, .p00, .d64, .g64, .zip, .gzip ], prompt: "Insert")
            myOpenPanel.open(for: window, { result in
                
                if result == .OK, let url = self.myOpenPanel.url {
                    
                    DispatchQueue.main.async { self.mm.open(disk: url, drive: id, options: [.force, .remember]) }
                }
            })
        }
    }
    
    @IBAction func insertRecentDiskAction(_ sender: NSMenuItem!) {
        
        // The tag contains the drive and the slot (see MediaManager.initUrlMenu)
        let drive = sender.tag >> 16
        let slot  = sender.tag & 0xFFFF
        
        insertRecentDiskAction(drive: drive, slot: slot)
    }
    
    func insertRecentDiskAction(drive: Int, slot: Int) {

        // let types: [vc64.FileType] = [ .D64, .T64, .PRG, .P00, .G64 ]

        if let emu = emu, let url = MediaManager.getRecentlyInsertedDiskURL(slot) {

            // Ask user to continue if the current disk contains modified data
            if !proceedWithUnsavedFloppyDisk(drive: emu.drive(drive)) { return }

            mm.open(disk: url, drive: drive)
        }
    }
    
    @IBAction func exportRecentDiskDummyAction8(_ sender: NSMenuItem!) {}
    @IBAction func exportRecentDiskDummyAction9(_ sender: NSMenuItem!) {}
    
    @IBAction func exportRecentDiskAction(_ sender: NSMenuItem!) {
        
        // The tag contains the drive and the slot (see MediaManager.initUrlMenu)
        let drive = sender.tag >> 16
        let slot = sender.tag & 0xFFFF
        
        exportRecentDiskAction(drive: drive, slot: slot)
    }
    
    func exportRecentDiskAction(drive id: Int, slot: Int) {
        
        if let url = mm.getRecentlyExportedDiskURL(slot, drive: id) {
            
            do {
                try mm.export(drive: id, to: url)
            } catch {
                showAlert(.cantExport(url: url), error: error)
            }
        }
    }
    
    @IBAction func clearRecentlyInsertedDisksAction(_ sender: Any!) {
        MediaManager.insertedFloppyDisks = []
    }
    
    @IBAction func clearRecentlyExportedDisksAction(_ sender: NSMenuItem!) {
        
        let drive = sender.tag
        mm.clearRecentlyExportedDiskURLs(drive: drive)
    }
    
    @IBAction func clearRecentlyInsertedTapesAction(_ sender: Any!) {
        MediaManager.insertedTapes = []
    }
    
    @IBAction func clearRecentlyAttachedCartridgesAction(_ sender: Any!) {
        MediaManager.attachedCartridges = []
    }
    
    @IBAction func ejectDiskAction(_ sender: NSMenuItem!) {
        
        ejectDiskAction(drive: sender.tag == 0 ? DRIVE8 : DRIVE9)
    }
    
    func ejectDiskAction(drive nr: Int) {
        
        if let emu = emu {
            
            let drive = emu.drive(nr)
            
            if proceedWithUnsavedFloppyDisk(drive: drive) {
                
                drive.ejectDisk()
                mm.clearRecentlyExportedDiskURLs(drive: nr)
            }
        }
    }
    
    @IBAction func exportDiskAction(_ sender: NSMenuItem!) {
        
        exportDiskAction(drive: sender.tag == 0 ? DRIVE8 : DRIVE9)
    }
    
    func exportDiskAction(drive nr: Int) {
        
        let nibName = NSNib.Name("DiskExporter")
        let exportPanel = DiskExporter(with: self, nibName: nibName)
        exportPanel?.showSheet(diskDrive: nr)
    }
    
    @IBAction func inspectDiskAction(_ sender: NSMenuItem!) {
        
        inspectDiskAction(drive: sender.tag == 0 ? DRIVE8 : DRIVE9)
    }
    
    func inspectDiskAction(drive nr: Int) {
        
        do {
            
            let panel = DiskInspector(with: self, nibName: "DiskInspector")
            try panel?.show(diskDrive: nr)
            
        } catch {
            
            showAlert(.cantDecode, error: error, window: window)
        }
    }
    
    @IBAction func writeProtectAction(_ sender: NSMenuItem!) {
        
        writeProtectAction(drive: sender.tag == 0 ? DRIVE8 : DRIVE9)
    }
    
    func writeProtectAction(drive nr: Int) {
        
        if let emu = emu {
            
            precondition(nr == DRIVE8 || nr == DRIVE9)
            emu.putAsync(.DSK_TOGGLE_WP, value: nr)
        }
    }
    
    @IBAction func drivePowerAction(_ sender: NSMenuItem!) {
        
        drivePowerAction(drive: sender.tag == 0 ? DRIVE8 : DRIVE9)
    }
    
    func drivePowerAction(drive nr: Int) {
        
        switch nr {
            
        case DRIVE8: config.drive8PowerSwitch = !config.drive8PowerSwitch
        case DRIVE9: config.drive9PowerSwitch = !config.drive9PowerSwitch
            
        default:
            fatalError()
        }         
    }
    
    //
    // Action methods (Included media)
    //

    // The media folder of the virtual machine (nil if the machine has not been saved yet)
    var mediaFolder: MediaFolder? { mydocument.rvm.map { MediaFolder(url: $0.mediaUrl) } }

    /* Updates one of the submenus listing the media that are kept in the virtual
     * machine. Returns false if there is nothing to offer: The machine has not
     * been saved yet, or it is write-protected and contains no media.
     */
    func updateIncludedMedia(_ item: NSMenuItem, files: [URL], image: NSImage, insert: Selector, add: Selector) -> Bool {

        item.submenu?.fill(media: files, tag: item.tag, image: image, insert: insert, add: add,
                           browse: #selector(MyController.browseIncludedMediaAction(_:)))

        return mydocument.rvm.map { !$0.isReadOnly || !files.isEmpty } ?? false
    }

    @IBAction func browseIncludedMediaAction(_ sender: NSMenuItem!) {

        guard let folder = mediaFolder else { return }

        do {
            if !FileManager.default.fileExists(atPath: folder.url.path) {

                try folder.create()
                mydocument.refreshRVM()
            }
            NSWorkspace.shared.open(folder.url)

        } catch {
            showAlert(.cantOpen(url: folder.url), error: error, async: true)
        }
    }

    // Lets the user choose media to be kept in the virtual machine
    func chooseIncludedMedia(_ suffixes: [String], proceed: @escaping ([URL]) -> Void) {

        let openPanel = MyOpenPanel()
        openPanel.configure(prompt: "Add")
        openPanel.allowedExtensions = suffixes + ["zip"]
        openPanel.panel.allowsMultipleSelection = true
        openPanel.open(for: window, { result in

            // Referring to the object keeps it alive. The panel doesn't own its delegate.
            let urls = openPanel.panel.urls
            if result == .OK { DispatchQueue.main.async { proceed(urls) } }
        })
    }

    func addIncludedMedia(_ suffixes: [String]) {

        guard let folder = mediaFolder else { return }

        chooseIncludedMedia(suffixes) { urls in

            do {
                for url in urls { try folder.add(url, suffixes: suffixes) }
            } catch {
                self.showAlert(.cantAddMedia, error: error, async: true)
            }

            // The folder may have been created
            self.mydocument.refreshRVM()
        }
    }

    @IBAction func includedDisksDummyAction(_ sender: NSMenuItem!) {}
    @IBAction func insertIncludedDiskAction(_ sender: NSMenuItem!) {

        // Ask user to continue if the current disk contains modified data
        guard let emu = emu, let url = sender.representedObject as? URL,
              proceedWithUnsavedFloppyDisk(drive: emu.drive(sender.tag)) else { return }

        // The media of the virtual machine are not added to the recently used lists
        mm.open(disk: url, drive: sender.tag, options: [])
    }

    @IBAction func includedTapesDummyAction(_ sender: NSMenuItem!) {}
    @IBAction func insertIncludedTapeAction(_ sender: NSMenuItem!) {

        if let url = sender.representedObject as? URL { mm.open(tape: url, options: []) }
    }

    @IBAction func includedCartridgesDummyAction(_ sender: NSMenuItem!) {}
    @IBAction func insertIncludedCartridgeAction(_ sender: NSMenuItem!) {

        if let url = sender.representedObject as? URL { mm.open(cartridge: url, options: [.reset]) }
    }

    @IBAction func addIncludedDisksAction(_ sender: NSMenuItem!) { addIncludedMedia(URL.diskSuffixes) }
    @IBAction func addIncludedTapesAction(_ sender: NSMenuItem!) { addIncludedMedia(URL.tapeSuffixes) }
    @IBAction func addIncludedCartridgesAction(_ sender: NSMenuItem!) { addIncludedMedia(URL.cartridgeSuffixes) }

    //
    // Action methods (Datasette menu)
    //
    
    @IBAction func insertTapeAction(_ sender: Any!) {
        
        myOpenPanel.configure(types: [ .tap, .zip, .gzip ], prompt: "Insert")
        myOpenPanel.open(for: window, { result in
            
            if result == .OK, let url = self.myOpenPanel.url {
                DispatchQueue.main.async { self.insertTapeAction(from: url) }
            }
        })
    }
    
    @IBAction func insertRecentTapeAction(_ sender: NSMenuItem!) {
        
        let slot  = sender.tag
        
        if let url = MediaManager.getRecentlyInsertedTapeURL(slot) {
            insertTapeAction(from: url)
        }
    }
    
    func insertTapeAction(from url: URL) {
        
        mm.open(tape: url)
    }
    
    @IBAction func ejectTapeAction(_ sender: Any!) {
        
        if let emu = emu {
            
            emu.datasette.ejectTape()
        }
    }
    
    @IBAction func playOrStopAction(_ sender: Any!) {
        
        if let emu = emu {
            
            if emu.datasette.info.playKey {
                emu.datasette.pressStop()
            } else {
                emu.datasette.pressPlay()
            }
        }
    }
    
    @IBAction func rewindAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.datasette.rewind()
        }
    }

    @IBAction func exportTapeAction(_ sender: Any!) {

        if let emu = emu {

            // Ask user to continue if the tape contains modified data (TODO)
            // if !proceedWithUnsavedFloppyDisk(drive: drive) { return }

            mySavePanel.configure(types: [ .tap ], prompt: "Export")
            mySavePanel.open(for: window, { result in

                if result == .OK, let url = self.mySavePanel.url {

                    do {

                        try emu.datasette.exportTape(url)

                    } catch {

                        self.showAlert(.cantExport(url: url), error: error, async: true)
                    }
                }
            })
        }
    }

    //
    // Action methods (Cartridge menu)
    //
    
    @IBAction func attachCartridgeAction(_ sender: Any!) {
        
        myOpenPanel.configure(types: [ .crt, .zip, .gzip ], prompt: "Insert")
        myOpenPanel.open(for: window, { result in
            
            if result == .OK, let url = self.myOpenPanel.url {
                
                DispatchQueue.main.async { self.mm.open(cartridge: url) }
            }
        })        
    }
    
    @IBAction func attachRecentCartridgeAction(_ sender: NSMenuItem!) {
        
        let slot  = sender.tag
        
        if let url = MediaManager.getRecentlyAtachedCartridgeURL(slot) {
            
            mm.open(cartridge: url)
        }
    }
    
    @IBAction func detachCartridgeAction(_ sender: Any!) {
        
        if let emu = emu {
            
            emu.expansionport.detachCartridge()
            emu.hardResetAsync()
        }
    }
    
    @IBAction func attachReuDummyAction(_ sender: Any!) {
        // Dummy action method to enable menu item validation
    }
    
    @IBAction func attachReuAction(_ sender: NSMenuItem!) {
        
        if let emu = emu {
            
            let capacity = sender.tag
            emu.expansionport.attachReuCartridge(capacity)
        }
    }
    
    @IBAction func attachGeoRamDummyAction(_ sender: Any!) {
        // Dummy action method to enable menu item validation
    }
    
    @IBAction func attachGeoRamAction(_ sender: NSMenuItem!) {
        
        if let emu = emu {
            
            let capacity = sender.tag
            emu.expansionport.attachGeoRamCartridge(capacity)
        }
    }
    
    @IBAction func attachIsepicAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.expansionport.attachIsepicCartridge()
        }
    }
    
    @IBAction func pressCartridgeButton1Action(_ sender: NSButton!) {
        
        if let emu = emu {
            
            emu.putAsync(.CRT_BUTTON_PRESS, value: 1)
            
            DispatchQueue.main.asyncAfter(deadline: .now() + 0.5) {
                self.emu!.putAsync(.CRT_BUTTON_RELEASE, value: 1)
            }
        }
    }
    
    @IBAction func pressCartridgeButton2Action(_ sender: NSButton!) {
        
        if let emu = emu {
            
            emu.putAsync(.CRT_BUTTON_PRESS, value: 2)
            
            DispatchQueue.main.asyncAfter(deadline: .now() + 0.5) {
                self.emu!.putAsync(.CRT_BUTTON_RELEASE, value: 2)
            }
        }
    }
    
    @IBAction func pressButtonDummyAction(_ sender: Any!) {
        // Dummy action method to enable menu item validation
    }
    
    @IBAction func setSwitchNeutralAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.putAsync(.CRT_SWITCH_NEUTRAL)
        }
    }
    
    @IBAction func setSwitchLeftAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.putAsync(.CRT_SWITCH_LEFT)
        }
    }
    
    @IBAction func setSwitchRightAction(_ sender: Any!) {
        
        if let emu = emu {
            emu.putAsync(.CRT_SWITCH_RIGHT)
        }
    }
    
    @IBAction func setSwitchDummyAction(_ sender: Any!) {
        // Dummy action method to enable menu item validation
    }

    @IBAction func exportCartridgeAction(_ sender: Any!) {

        if let emu = emu {

            // Ask user to continue if the cartridge contains modified data (TODO)
            // if !proceedWithUnsavedFloppyDisk(drive: drive) { return }

            mySavePanel.configure(types: [ .crt ], prompt: "Export")
            mySavePanel.open(for: window, { result in

                if result == .OK, let url = self.mySavePanel.url {

                    do {

                        try emu.expansionport.write(toFile: url)

                    } catch {
                        
                        self.showAlert(.cantExport(url: url), error: error, async: true)
                    }
                }
            })
        }
    }

    @IBAction func inspectCartridgeAction(_ sender: Any!) {
        
        if let emu = emu {
            
            let panel = CartridgeInspector(with: self, nibName: "CartridgeInspector")
            panel?.show(expansionPort: emu.expansionport)
        }
    }
    
    //
    // Action methods (Window menu)
    //
    
    // Resizes the window such that every texture line hits a display line
    @IBAction func autoResizeWindow(_ sender: NSMenuItem!) {
        
        let height = renderer.canvas.visible.height * 2
        
        loginfo(.metal, "Old metal view: \(metal.frame)")
        loginfo(.metal, "Visible texture lines: \(height)")
        
        adjustWindowSize(height: height)
        
        loginfo(.metal, "New metal view: \(metal.frame)")
    }
}
