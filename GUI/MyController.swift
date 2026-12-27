// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

@MainActor
class MyController: NSWindowController, MessageListener {
    
    var pref: Preferences { return myAppDelegate.pref }
    
    // Reference to the connected document
    var mydocument: MyDocument!
    var initialized: Bool { return mydocument != nil }
    
    // File panels
    let myOpenPanel = MyOpenPanel()
    let mySavePanel = MySavePanel()
    
    // Emulator proxy (bridge between the Swift frontend and the C++ backend)
    var emu: EmulatorProxy? { return mydocument.emu }
    
    // Media manager (handles the import and export of media files)
    var mm: MediaManager { return mydocument.mm }
    
    // Auxiliary windows of this emulator instance
    var inspectors: [Inspector] = []
    var dashboards: [Dashboard] = []
    
    // Settings panel
    var settings: SettingsWindowController? { myAppDelegate.settingsController }
    
    // Snapshot and screenshot browsers
    var snapshotBrowser: SnapshotViewer?
    var screenshotBrowser: ScreenshotViewer?
    
    // The current emulator configuration
    var config: Configuration!
    
    // Audio Engine
    var macAudio: MacAudio!
    
    // Game pad manager
    var gamePadManager: GamePadManager!
    var gamePad1: GamePad? { return gamePadManager.gamePads[config.gameDevice1] }
    var gamePad2: GamePad? { return gamePadManager.gamePads[config.gameDevice2] }
    
    // Keyboard controller
    var keyboard: KeyboardController!
    
    // Virtual keyboard
    var virtualKeyboard: VirtualKeyboardController?
    
    // Speedometer to measure clock frequence and frames per second
    var speedometer = Speedometer()
    
    // Remembers if an illegal instruction has jammed the CPU
    var jammed = false
    
    // Remembers if audio is muted (master volume of both channels is 0)
    var muted = false
    
    // Indicates if a status bar is shown
    var statusBar = true

    // Indicates that the configuration has changed and the GUI needs a refresh
    var configIsDirty = false
    
    // Information message shown in the status bar
    var infoText: String?
    var infoText2: String?
    
    // Small disk icon to be shown in NSMenuItems
    static let iconSize = CGSize(width: 16, height: 16)
    var smallDisk = NSImage(named: "diskTemplate")!.resize(size: iconSize)
    var smallTape = NSImage(named: "tapeTemplate")!.resize(size: iconSize)
    var smallCart = NSImage(named: "crtTemplate")!.resize(size: iconSize)
    
    // Remembers the running state for the pauseInBackground feature
    var pauseInBackgroundSavedState = false
    
    //
    // Outlets
    //
    
    // Main screen
    @IBOutlet weak var metal: MetalView!
    
    var renderer: Renderer!
    
    // Status bar
    @IBOutlet weak var greenLED8: NSButton!
    @IBOutlet weak var greenLED9: NSButton!
    @IBOutlet weak var redLED8: NSButton!
    @IBOutlet weak var redLED9: NSButton!
    @IBOutlet weak var diskIcon8: NSButton!
    @IBOutlet weak var diskIcon9: NSButton!
    @IBOutlet weak var trackNumber8: NSTextField!
    @IBOutlet weak var trackNumber9: NSTextField!
    @IBOutlet weak var spinning8: NSProgressIndicator!
    @IBOutlet weak var spinning9: NSProgressIndicator!
    
    @IBOutlet weak var haltIcon: NSButton!
    @IBOutlet weak var serverIcon: NSButton!
    @IBOutlet weak var trackIcon: NSButton!
    @IBOutlet weak var muteIcon: NSButton!
    @IBOutlet weak var tapeIcon: NSButton!
    @IBOutlet weak var tapeCounter: NSTextField!
    @IBOutlet weak var tapeProgress: NSProgressIndicator!
    @IBOutlet weak var crtIcon: NSButton!
    
    @IBOutlet weak var warpIcon: NSButton!
    @IBOutlet weak var activityType: NSPopUpButton!
    @IBOutlet weak var activityInfo: NSTextField!
    @IBOutlet weak var activityBar: NSLevelIndicator!
    @IBOutlet weak var speedStepper: NSStepper!
    
    // Toolbar
    var toolbar: MyToolbar { (window?.toolbar as? MyToolbar)! }
}

extension MyController {
    
    // Provides the undo manager
    override open var undoManager: UndoManager? { return metal.undoManager }
    
    //
    // Initializing
    //
    
    override open func windowDidLoad() {
        
        if !initialized { commonInit() }
    }
    
    func commonInit() {
        
        loginfo(.lifetime)
        assert(!initialized, "Double-initialization of MyController")
        
        mydocument = document as? MyDocument
        config = Configuration(with: self)
        macAudio = MacAudio(with: self)
        
        // Create toolbar
        window?.toolbar = MyToolbar(controller: self)
        
        // Create keyboard controller
        keyboard = KeyboardController(parent: self)
        assert(keyboard != nil, "Failed to create keyboard controller")
        
        // Create game pad manager
        gamePadManager = GamePadManager(parent: self)
        assert(gamePadManager != nil, "Failed to create game pad manager")
        
        // Setup renderer
        renderer = Renderer(view: metal,
                            device: MTLCreateSystemDefaultDevice()!,
                            controller: self)
        
        // Setup window
        configureWindow()
        
        // Launch the emulator
        launch()
        
        // Apply all GUI related user defaults
        pref.applyUserDefaults()
        config.applyUserDefaults()

        // Start receiving game pad events
        gamePadManager.registerWithBackend()
        
        do {
            // Press the virtual power switch
            try emu?.powerOnAsync()
            
            // Start emulation
            try emu?.runAsync()
            
        } catch {
            
            // Switch off
            emu?.powerOffAsync()
        }
        
        // Update toolbar
        toolbar.validateVisibleItems()
        
        // Update status bar
        refreshStatusBar()
    }
    
    func configureWindow() {
        
        // Add status bar
        window?.autorecalculatesContentBorderThickness(for: .minY)
        window?.setContentBorderThickness(32.0, for: .minY)
        statusBar = true
        
        // Adjust size and enable auto-save for window coordinates
        adjustWindowSize()
        window?.windowController?.shouldCascadeWindows = false // true ?!
        let name = NSWindow.FrameAutosaveName("dirkwhoffmann.de.virtualC64.window")
        window?.setFrameAutosaveName(name)
        
        // Enable fullscreen mode
        window?.collectionBehavior = .fullScreenPrimary
    }
    
    func launch() {
        
        do {
            
            if BuildSettings.msgCallback {
                
                // Messages arrive on the main thread, through processMessage
                try emu!.launch(listener: self)
                
            } else {
                
                try emu?.launch()
            }
            
        } catch {
            
            // Something terrible happened
            shutDown()
            mydocument.showLaunchAlert(error: error)
        }
    }
    
    //
    // Timer and message processing
    //
    
    func update(frames: Int64) {
        
        // Process pending game pad events
        myAppDelegate.gamepads.poll()

        // Refresh the GUI if the configuration has changed (once per frame)
        if configIsDirty {
            configIsDirty = false
            refreshStatusBar()
            settings?.refresh()
        }
        
        if frames % 5 == 0 {
            
            // Animate the inspectors
            for inspector in inspectors { inspector.continuousRefresh() }
            
            // Animate the dashboards
            for dashboard in dashboards { dashboard.continuousRefresh() }
            
            // Update the cartridge LED
            if emu?.expansionport.traits.leds ?? 0 > 0 {
                let led = emu!.expansionport.info.led ? 1 : 0
                if crtIcon.tag != led {
                    crtIcon.tag = led
                    crtIcon.image = NSImage(named: led == 1 ? "crtLedOnTemplate" : "crtTemplate")
                    crtIcon.needsDisplay = true
                }
            }
        }
        
        // Do less times...
        if (frames % 16) == 0 {
            
            updateSpeedometer()
        }
        
        // Do lesser times...
        if (frames % 256) == 0 {
            
            // Let the cursor disappear in fullscreen mode
            if renderer.fullscreen &&
                CGEventSource.secondsSinceLastEventType(.combinedSessionState,
                                                        eventType: .mouseMoved) > 1.0 {
                NSCursor.setHiddenUntilMouseMoves(true)
            }
        }
    }
    
    // Receives the messages of the emulator (see MessageListener)
    func processMessage(_ msg: Message, attachment: String, exception: ExceptionWrapper?) {
        
        process(messsage: msg, attachment: attachment, exception: exception)
    }
    
    func process(messsage msg: Message, attachment attachedString: String, exception: ExceptionWrapper?) {
        
        var value: Int { return Int(msg.value) }
        var nr: Int { return Int(msg.drive.nr) }
        var halftrack: Int { return Int(msg.drive.value) }
        var drive: vc64.DriveMsg { return msg.drive }
        var pc: Int { return Int(msg.cpu.pc) }
        var vol: Int { return Int(msg.drive.volume) }
        var pan: Int { return Int(msg.drive.pan) }

        // Only proceed if the proxy object is still alive
        if emu == nil { return }
        
        switch msg.type {
            
        case .CONFIG:
            
            // The status bar and the settings are refreshed once per frame (see update(frames:))
            configIsDirty = true
            if let exception = exception {

                // This is an internal error, which only goes to the log
                let cfg = msg.config
                var item = "configuration scheme"
                if cfg.option >= 0 {
                    item = EmulatorProxy.key(forOption: Int(cfg.option)) + " = \(cfg.value)"
                    if cfg.id >= 0 { item += " (component \(cfg.id))" }
                }
                warn("Failed to change the configuration. \(item): \(exception.what)")

            } else if msg.config.option < 0 || emu!.c64.isWorkspaceOption(Int(msg.config.option)) {

                // A setting of the workspace has changed (a scheme changes several)
                mydocument.noteChange()
            }

        case .POWER:
            myAppDelegate.updateSleepPrevention()
            
            if value != 0 {

                // The setup is complete. From now on, changes need saving.
                mydocument.setupDidFinish()

                renderer.canvas.open(delay: 2)
                virtualKeyboard = nil
                
                if let url = mydocument.launchURL {

                    switch url.pathExtension.lowercased() {

                    case "rvm":
                        do { try mydocument.loadRVM() } catch {
                            showAlert(.cantOpen(url: url), error: error, async: true)
                        }
                    case "vc64":
                        do { try mydocument.importWorkspace(url: url) } catch {
                            showAlert(.cantOpen(url: url), error: error, async: true)
                        }
                    default:
                        mm.process(url: url)
                    }
                    mydocument.launchURL = nil
                }

                /* Run the --exec commands, in the first machine only. They are
                 * queued behind the workspace script (if any), so they apply on
                 * top of the loaded configuration.
                 */
                for command in myAppDelegate.takeLaunchCommands() {
                    emu?.retroShell.execute(command)
                }
            }
            
            clearInfo()
            settings?.refresh()
            
        case .RUN:
            myAppDelegate.updateSleepPrevention()
            jammed = false
            toolbar.updateToolbar()
            refreshStatusBar()
            clearInfo()

        case .PAUSE:
            myAppDelegate.updateSleepPrevention()
            toolbar.updateToolbar()
            refreshStatusBar()

        case .STEP:
            clearInfo()
            
        case .EOL_REACHED, .EOF_REACHED:
            break
            
        case .RESET:
            clearInfo()

        case .SHUTDOWN:
            shutDown()
            
        case .ABORT:
            loginfo(.shutdown, "Aborting with exit code \(value)")
            exit(Int32(value))
            
        case .EASTER_EGG, .WARP, .TRACK:
            refreshStatusBar()
            
        case .MUTE:
            muted = value != 0
            refreshStatusBar()
            
        case .RSH_CLOSE:
            renderer.console.close(delay: 0.25)
            
        case .RSH_UPDATE:
            renderer.console.isDirty = true

        case .RSH_SWITCH:
            break
            
        case .RSH_DEBUGGER:
            break
            
        case .RSH_WAIT:
            renderer.console.isDirty = true
            
        case .RSH_ERROR:
            NSSound.beep()
            renderer.console.isDirty = true

        case .RSH_DONE:
            break
            
        case .GUARD_UPDATED:
            break
            
        case .BREAKPOINT_REACHED:
            break
            
        case .WATCHPOINT_REACHED:
            break
            
        case .BEAMTRAP_REACHED:
            break
            
        case .CPU_JAMMED:
            jammed = true
            refreshStatusBar()
            
        case .CPU_JUMPED:
            break
            
        case .VIDEO_FORMAT:
            renderer.canvas.updateTextureRect()
            
        case .DRIVE_STEP:
            macAudio.playStepSound(volume: vol, pan: pan)
            refreshStatusBarTracks(drive: nr)
            
        case .DISK_INSERT:
            macAudio.playInsertSound(volume: vol, pan: pan)
            refreshStatusBarDiskIcons(drive: nr)
            if exception == nil { mydocument.noteChange() }

        case .DISK_EJECT:
            macAudio.playEjectSound(volume: vol, pan: pan)
            refreshStatusBarDiskIcons(drive: nr)
            mydocument.noteChange()

        case .DISK_MODIFIED:
            refreshStatusBar()

            // Saving clears the flag, which is reported, too
            if emu!.drive8.info.hasModifiedDisk || emu!.drive9.info.hasModifiedDisk {
                mydocument.noteChange()
            }

        case .DISK_PROTECTED:
            refreshStatusBar()
            mydocument.noteChange()

        case .FILE_FLASHED:
            break
            
        case .DRIVE_LED,
                .SER_BUSY,
                .SER_IDLE,
                .DRIVE_MOTOR:
            refreshStatusBar()
            
        case .MON_SETTING:
            renderer.process(message: msg)

        case .SHADER_SETTING:
            break // Only used by Silicium
            
        case .DRIVE_CONNECT,
                .DRIVE_POWER where drive.value == 0:
            hideOrShowDriveMenus()
            refreshStatusBar()
            
        case .DRIVE_POWER where drive.value != 0:
            macAudio.playPowerSound(volume: vol, pan: pan)
            hideOrShowDriveMenus()
            refreshStatusBar()
            
        case .DRIVE_POWER_SAVE:
            break
            
        case .VC1530_CONNECT:
            hideOrShowDriveMenus()
            refreshStatusBar()
            
        case .VC1530_TAPE:
            refreshStatusBar()
            if exception == nil { mydocument.noteChange() }
            
        case .VC1530_PLAY:
            refreshStatusBar()
            
        case .VC1530_MOTOR:
            refreshStatusBar()
            
        case .VC1530_COUNTER:
            refreshStatusBar()
            
        case .CRT_ATTACHED:
            refreshStatusBar()
            if exception == nil { mydocument.noteChange() }
            
        case .KB_PRESS, .KB_RELEASE, .KB_LOCK, .KB_UNLOCK:
            
            if virtualKeyboard?.window?.isVisible == true {
                virtualKeyboard!.refresh()
            }
            
        case .SHAKING:
            if pref.releaseMouseByShaking {
                metal.releaseMouse()
            }
            
        case .SNAPSHOT_RESTORED:
            if exception == nil { mydocument.noteChange() }
            refreshStatusBar()
            hideOrShowDriveMenus()
            
        case .SNAPSHOT_SAVED:
            mydocument.snapshotDidSave(error: exception.map { AppError($0) })

        case .HIBERNATED:
            mydocument.hibernateDidFinish(error: exception.map { AppError($0) })

        case .RVM_CHANGED:
            mydocument.rvmDidChange()

        case .RVM_UPDATED:
            mydocument.refreshRVM()

        case .WORKSPACE_LOADED:
            mydocument.workspaceDidLoad()
            
        case .XRAY:
            break
            
        case .ALARM:
            loginfo(.events, "Received Alarm \(msg.value)")
            
        case .RS232_IN:
            var c = emu?.userPort.rs232.readIncomingPrintableByte() ?? -1
            while c != -1 {
                // serialIn += String(UnicodeScalar(UInt8(c)))
                // print("IN: \(UnicodeScalar(UInt8(c)))")
                c = emu?.userPort.rs232.readIncomingPrintableByte() ?? -1
            }
            
        case .RS232_OUT:
            var c = emu?.userPort.rs232.readOutgoingPrintableByte() ?? -1
            while c != -1 {
                // serialOut += String(UnicodeScalar(UInt8(c)))
                // print("OUT: \(UnicodeScalar(UInt8(c)))")
                c = emu?.userPort.rs232.readOutgoingPrintableByte() ?? -1
            }
            
        case .SRV_STATE:
            refreshStatusBar()
            settings?.refresh()

        case .SRV_RECEIVE, .SRV_SEND:
            break
                        
        case .ROM_LOADED:
            // A failure is reported to the caller of the load function
            refreshStatusBar()
            if exception == nil { mydocument.noteChange() }
            
        case .DRIVE_READ, .DRIVE_WRITE, .RS232:
            // Results of requests that this app does not send
            break
            
        case .QUEUE_FULL:
            warn("The command queue is full. Commands are dropped.")
            
        default:
            // A message that this app does not know must not bring it down
            warn("Unknown message: \(msg)")
        }
        
        // Pass message to all open auxiliary windows
        for inspector in inspectors { inspector.process(messsage: msg) }
        for dashboard in dashboards { dashboard.process(messsage: msg) }
    }
    
    func setInfo(_ text: String?, _ text2: String? = nil) {
        
        infoText = text
        infoText2 = text2
        refreshStatusBar()
    }
    
    func clearInfo() {
        
        infoText = nil
        infoText2 = nil
    }
}
