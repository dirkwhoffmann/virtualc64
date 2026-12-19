// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

/* The game pad backend of the application
 *
 * Game pads are handled by rilib, a thin layer on top of SDL3. SDL maintains a
 * single event queue per process, so all emulator windows share one backend.
 * The backend forwards the events to the game pad manager of each window and
 * keeps the user's mapping overrides (one SDL mapping string per device GUID).
 */
@MainActor
class GamepadBackend: NSObject, GamepadManagerDelegate {

    // The rilib game pad manager
    let sdl = GamepadManagerProxy()

    // User-defined mappings (GUID -> SDL mapping string)
    private(set) var overrides: [String: String] = [:]

    // The game pad managers of all open windows
    private struct Listener { weak var manager: GamePadManager? }
    private var listeners: [Listener] = []

    override init() {

        super.init()

        // Load the user's mappings
        if let dict = UserDefaults.standard.dictionary(forKey: Keys.Dev.mappings) as? [String: String] {
            overrides = dict
        }
    }

    //
    // Starting and stopping
    //

    func start() {

        if sdl.isRunning { return }

        sdl.delegate = self
        sdl.mappingProvider = { [weak self] guid in
            MainActor.assumeIsolated { self?.overrides[guid] ?? "" }
        }

        if !sdl.start() {
            warn("Failed to initialize the game pad backend")
            return
        }

        // Register the bundled device database
        if let url = Bundle.main.url(forResource: "gamecontrollerdb", withExtension: "txt"),
           let text = try? String(contentsOf: url, encoding: .utf8) {

            let count = sdl.addMappings(text)
            loginfo(.hid, "Registered \(count) game controller mappings")
        }
    }

    func shutDown() {

        sdl.stop()
    }

    //
    // Managing windows
    //

    func register(_ manager: GamePadManager) {

        start()
        listeners.append(Listener(manager: manager))

        // Announce the game pads that are already connected
        for pad in sdl.gamepads { manager.sdlDeviceAdded(id: pad.padId) }
    }

    func unregister(_ manager: GamePadManager) {

        listeners.removeAll { $0.manager == nil || $0.manager === manager }
    }

    private var managers: [GamePadManager] { listeners.compactMap { $0.manager } }

    //
    // Processing events
    //

    // Processes all pending SDL events (called once per frame by each window)
    func poll() {

        sdl.poll()
    }

    func gamepadAdded(_ padId: Int) {

        for m in managers { m.sdlDeviceAdded(id: padId) }
    }

    func gamepadRemoved(_ padId: Int) {

        for m in managers { m.sdlDeviceRemoved(id: padId) }
    }

    func gamepadAxis(_ padId: Int, axis: Int, value: Int) {

        for m in managers { m.sdlAxisEvent(id: padId, axis: axis, value: value) }
    }

    func gamepadButton(_ padId: Int, button: Int, down: Bool) {

        for m in managers { m.sdlButtonEvent(id: padId, button: button, down: down) }
    }

    //
    // Managing mappings
    //

    // Returns the mapping that is currently in effect for a device
    func mapping(id: Int) -> String {

        return sdl.gamepad(id)?.mapping ?? ""
    }

    // Overrides the mapping of a device (takes effect immediately)
    func setMapping(id: Int, mapping: String) {

        guard let info = sdl.gamepad(id) else { return }

        // Ignore white space and commas at both ends when comparing
        func normalized(_ s: String) -> String {
            s.trimmingCharacters(in: CharacterSet(charactersIn: ", \t"))
        }

        if mapping.isEmpty || normalized(mapping) == normalized(info.defaultMapping) {
            overrides[info.guid] = nil
        } else {
            overrides[info.guid] = mapping
        }
        sdl.applyStoredMappings()
    }

    // Removes all user-defined mappings (takes effect immediately)
    func reset() {

        overrides = [:]
        sdl.applyStoredMappings()
    }

    func save() {

        loginfo(.hid)
        UserDefaults.standard.set(overrides, forKey: Keys.Dev.mappings)
    }
}
