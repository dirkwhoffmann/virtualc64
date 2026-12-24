// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import Cocoa

/* Command line options. The syntax is the same as SiC64's:
 *
 *   VirtualC64 [options] [file]
 *
 *   -e, --exec <command>   Executes a RetroShell command after startup.
 *                          May be given multiple times.
 *   -n, --native <bool>    Accepted for compatibility with SiC64. VirtualC64
 *                          always integrates with the OS.
 *   -h, --help             Displays help on the command line options.
 *
 * Options added by macOS or Xcode (-NS..., -Apple..., -psn_...) are skipped.
 */
struct LaunchOptions {

    // RetroShell commands to run after startup (--exec)
    var commands: [String] = []

    // The file to open (positional argument)
    var file: URL?

    // Set if --help was given
    var help = false

    // Problems found while parsing
    var errors: [String] = []

    static let helpText = """
    Usage: VirtualC64 [options] [file]
    VirtualC64 - C64 emulator

    Options:
      -e, --exec <command>      Executes a command after startup. May be given
                                multiple times.
      -n, --native <true|false> Accepted for compatibility with SiC64.
      -h, --help                Displays help on commandline options.

    Arguments:
      file                      The file to open.

    """

    init(_ arguments: [String]) {

        var i = 0

        // Returns the value of an option, given separately or after '='
        func value(of option: String, inline: String?) -> String? {

            if let inline = inline { return inline }
            i += 1
            if i < arguments.count { return arguments[i] }
            errors.append("Missing value after '\(option)'.")
            return nil
        }

        while i < arguments.count {

            let arg = arguments[i]

            if arg.hasPrefix("-psn_") {

                // Process serial number added by older versions of macOS

            } else if arg.hasPrefix("-NS") || arg.hasPrefix("-Apple") {

                // Cocoa option (e.g., -NSDocumentRevisionsDebugMode YES)
                i += 1

            } else if arg.hasPrefix("-") && arg != "-" {

                let parts = arg.split(separator: "=", maxSplits: 1).map(String.init)
                let name = parts[0]
                let inline = parts.count > 1 ? parts[1] : nil

                switch name {

                case "-e", "--exec":
                    if let command = value(of: name, inline: inline) { commands.append(command) }

                case "-n", "--native":
                    if let flag = value(of: name, inline: inline), !["true", "false"].contains(flag.lowercased()) {
                        errors.append("Invalid value for --native: expected true or false")
                    }

                case "-h", "--help", "-?":
                    help = true

                default:
                    errors.append("Unknown option '\(name)'.")
                }

            } else if file == nil {

                file = URL(fileURLWithPath: arg).standardizedFileURL

            } else {

                errors.append("Unexpected argument '\(arg)'.")
            }

            i += 1
        }
    }
}

@MainActor @objc(MyApplication)
class MyApplication: NSApplication {
    
}

@MainActor @main @objc
class MyAppDelegate: NSObject, NSApplicationDelegate {
    
    @IBOutlet weak var drive8Menu: NSMenuItem!
    @IBOutlet weak var drive8InsertRecent: NSMenuItem!
    @IBOutlet weak var drive8ExportRecent: NSMenuItem!
    
    @IBOutlet weak var drive9Menu: NSMenuItem!
    @IBOutlet weak var drive9InsertRecent: NSMenuItem!
    @IBOutlet weak var drive9ExportRecent: NSMenuItem!
    
    @IBOutlet weak var datasetteMenu: NSMenuItem!
    
    // Replace the old document controller by instantiating a custom controller
    let myDocumentController = MyDocumentController()
    
    // Indicates if the CapsLock key should control warp mode
    var mapCapsLockWarp = true
    
    // Preferences
    var pref: Preferences!
    var settingsController: SettingsWindowController?
    
    // Game pad backend (shared by all windows)
    let gamepads = GamepadBackend()
    
    // Command line options
    let options = LaunchOptions(Array(CommandLine.arguments.dropFirst()))

    // The --exec commands, handed out once (see takeLaunchCommands)
    private var launchCommands: [String]?
    
    // User activity token obtained in applicationDidFinishLaunching()
    var token: NSObjectProtocol!

    // Activity token held while the Mac is kept from sleeping
    var sleepToken: NSObjectProtocol?
    
    override init() {
        
        super.init()
        pref = Preferences()

        // Print the help text and leave before anything is set up
        if options.help {
            print(LaunchOptions.helpText, terminator: "")
            exit(0)
        }

        launchCommands = options.commands
    }

    // Returns the --exec commands to the first caller, and nothing to later ones
    func takeLaunchCommands() -> [String] {

        defer { launchCommands = nil }
        return launchCommands ?? []
    }
    
    public func applicationSupportsSecureRestorableState(_ app: NSApplication) -> Bool {
        
        return true
    }
    
    public func application(_ application: NSApplication, open urls: [URL]) {
        
        loginfo(.lifetime, "application(open urls: \(urls))")
    }
    
    public func applicationDidFinishLaunching(_ aNotification: Notification) {
        
        token = ProcessInfo.processInfo.beginActivity(options: [ .suddenTerminationDisabled ], reason: "Running an emulator")
        loginfo(.lifetime, "Launched with arguments \(CommandLine.arguments.dropFirst())")

        // Report invalid command line options
        if !options.errors.isEmpty {

            let message = options.errors.joined(separator: "\n")
            FileHandle.standardError.write((message + "\n").data(using: .utf8)!)

            let alert = NSAlert()
            alert.alertStyle = .warning
            alert.messageText = "Invalid command line options"
            alert.informativeText = message + "\n\nRun VirtualC64 --help for the supported options."
            alert.runModal()
        }

        // Open the file given on the command line
        if let url = options.file { openLaunchFile(url) }
    }

    /* Cocoa opens files given on the command line by itself, unless it takes
     * them for the value of a preceding option (e.g. after --exec=command).
     * The file is opened here unless Cocoa has already tried (successfully
     * or not, as a second attempt would report a failure twice).
     */
    private func openLaunchFile(_ url: URL) {

        if myDocumentController.requestedURLs.contains(url) { return }

        let isOpen = NSDocumentController.shared.documents.contains { doc in
            let docUrl = doc.fileURL ?? (doc as? MyDocument)?.launchURL
            return docUrl?.standardizedFileURL == url
        }
        if isOpen { return }

        NSDocumentController.shared.openDocument(withContentsOf: url, display: true) { _, _, error in
            if let error = error { NSApp.presentError(error) }
        }
    }

    public func applicationShouldOpenUntitledFile(_ sender: NSApplication) -> Bool {

        // Don't add an empty machine next to the one given on the command line
        return options.file == nil
    }
    
    public func applicationShouldTerminate(_ sender: NSApplication) -> NSApplication.TerminateReply {
        
        loginfo(.shutdown, "Delay a bit to let audio fade out...")
        usleep(250000)
        loginfo(.shutdown, "OK...")
        
        return .terminateNow
    }
    
    public func applicationWillTerminate(_ aNotification: Notification) {
        
        loginfo(.lifetime)
        gamepads.shutDown()
        MediaFile.cleanUp()
        ProcessInfo.processInfo.endActivity(token)
    }
}

//
// Personal delegation methods
//

@MainActor
extension MyAppDelegate {
    
    var documents: [MyDocument] {
        return NSDocumentController.shared.documents as? [MyDocument] ?? []
    }
    var windows: [NSWindow] {
        return documents.compactMap({ $0.windowForSheet })
    }
    var controllers: [MyController] {
        return documents.compactMap({ $0.windowForSheet?.windowController as? MyController })
    }
    var proxies: [EmulatorProxy?] {
        return documents.map({ $0.emu })
    }
    
    static var currentController: MyController? {
        didSet {
            if currentController !== oldValue {
                oldValue?.emu?.putAsync(.FOCUS, value: 0)
                currentController?.emu?.putAsync(.FOCUS, value: 1)
            }
        }
    }
    
    // Keeps the Mac awake while an emulator is running, if the user wants that
    func updateSleepPrevention(closing: MyController? = nil) {

        let awake = pref.preventSleepWhileRunning && controllers.contains {
            $0 !== closing && $0.emu?.running == true
        }

        if awake && sleepToken == nil {

            sleepToken = ProcessInfo.processInfo.beginActivity(options: [ .idleSystemSleepDisabled ],
                                                               reason: "Running an emulator")

        } else if !awake, let token = sleepToken {

            ProcessInfo.processInfo.endActivity(token)
            sleepToken = nil
        }
    }

    // Callen when a HID device has been added
    func deviceAdded() {
        settingsController?.refresh()
    }
    
    // Callen when a HID device has been removed
    func deviceRemoved() {
        settingsController?.refresh()
    }
}

@MainActor var myApp: MyApplication { return NSApp as! MyApplication }
@MainActor var myAppDelegate: MyAppDelegate { return NSApp.delegate as! MyAppDelegate }
