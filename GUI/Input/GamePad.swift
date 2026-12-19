// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import IOKit.hid

// SDL's standard game pad buttons and axes (SDL_GamepadButton, SDL_GamepadAxis)
enum SDLButton: Int {

    case south = 0, east, west, north, back, guide, start, leftStick, rightStick
    case leftShoulder, rightShoulder, dpadUp, dpadDown, dpadLeft, dpadRight
}

enum SDLAxis: Int {

    case leftX = 0, leftY, rightX, rightY, leftTrigger, rightTrigger
}

/* An object of this class represents an input device connected to the Game
 * Port. The object can either represent a connected game pad, a connected HID
 * mouse, or a keyboard emulated device. In the first case, the object
 * translates the events delivered by the game pad backend (rilib / SDL) to
 * GamePadAction events. In the last case, it translates keyboard events to
 * GamePadAction events by utilizing a key map.
 */
@MainActor
class GamePad {
    
    // References
    var manager: GamePadManager
    var prefs: Preferences { return manager.controller.pref }
    var config: Configuration { return manager.controller.config }
    
    // The control port this device is connected to (0, 1, or nil)
    var port: Int? { didSet { assert(port == nil || port == 0 || port == 1) } }

    // Reference to the HID device (mice)
    var device: IOHIDDevice?

    // SDL's instance ID (game pads)
    var sdlId: Int?

    // Device information as reported by SDL (game pads)
    var sdlInfo: GamepadInfoProxy? {
        return sdlId.flatMap { myAppDelegate.gamepads.sdl.gamepad($0) }
    }

    var vendorID: String {
        if let info = sdlInfo { return "\(info.vendorId)" }
        return device?.vendorID ?? ""
    }
    var productID: String {
        if let info = sdlInfo { return "\(info.productId)" }
        return device?.productID ?? ""
    }
    var version: String {
        if let info = sdlInfo { return "\(info.productVersion)" }
        return device?.versionNumberKey ?? ""
    }
    var locationID: String { return device?.locationID ?? "" }
    
    // Type of the managed device (joystick or mouse)
    var type: ControlPortDevice
    var isMouse: Bool { return type == .MOUSE }
    var isJoystick: Bool { return type == .JOYSTICK }
    
    // Name of the managed device
    var name = ""
    
    // Icon of this device
    var icon: NSImage?
    
    // Indicates if SDL knows this device (only meaningful for game pads)
    var isKnown: Bool { return sdlInfo?.known ?? false }

    // Keymap of the managed device (only set for keyboard emulated devices)
    var keyMap: Int?
    
    // Indicates if a joystick emulation key is currently pressed
    var keyUp = false, keyDown = false, keyLeft = false, keyRight = false
    
    // Indicates if other components should be notified when the device is used
    // var notify = false
    
    /* Rescued information from the latest invocation of the action function.
     * This information is utilized to determine whether a joystick event has
     * to be triggered.
     */
    var oldEvents: [Int: [GamePadAction]] = [:]
    
    init(manager: GamePadManager, device: IOHIDDevice? = nil, sdlId: Int? = nil, type: ControlPortDevice) {
        
        self.manager = manager
        self.device = device
        self.sdlId = sdlId
        self.type = type
        
        if let info = sdlInfo {
            name = info.name
        } else {
            name = device?.name ?? "HID device"
        }
        // icon = NSImage(named: isMouse ? "devMouseTemplate" : "devGamepad1Template")!
        icon = isMouse ? Symbol.get(.mouse) : Symbol.get(.gamecontroller)
    }
    
    func property(key: String) -> String? {
        
        if device != nil {
            if let prop = IOHIDDeviceGetProperty(device!, key as CFString) {
                return "\(prop)"
            }
        }
        return nil
    }
    
    func dump() {
        
        print(name != "" ? "\(name) " : "Placeholder device ", terminator: "")
        print(isMouse ? "(Mouse) " : "", terminator: "")
        print(port != nil ? "[\(port!)]" : "[-] ", terminator: "")
        print(vendorID == "" ? "" : "v: \(vendorID) ", terminator: "")
        print(productID == "" ? "" : "v: \(productID) ", terminator: "")
        print(locationID == "" ? "" : "v: \(locationID) ")
        print("")
    }
    
    //
    // Responding to keyboard events
    //
    
    // Binds a key to a gamepad action
    func bind(key: MacKey, action: GamePadAction) {
        
        guard let n = keyMap else { return }
        
        // Avoid double mappings
        unbind(action: action)
        
        prefs.keyMaps[n][key] = action.rawValue
    }
    
    // Removes a key binding to the specified gampad action (if any)
    func unbind(action: GamePadAction) {
        
        guard let n = keyMap else { return }
        
        for (k, dir) in prefs.keyMaps[n] where dir == action.rawValue {
            prefs.keyMaps[n][k] = nil
        }
    }
    
    // Translates a key press event to a list of gamepad actions
    func keyDownEvents(_ macKey: MacKey) -> [GamePadAction] {
        
        guard let n = keyMap, let direction = prefs.keyMaps[n][macKey] else { return [] }
        
        switch GamePadAction(rawValue: direction) {
            
        case .PULL_UP:
            keyUp = true
            return [.PULL_UP]
            
        case .PULL_DOWN:
            keyDown = true
            return [.PULL_DOWN]
            
        case .PULL_LEFT:
            keyLeft = true
            return [.PULL_LEFT]
            
        case .PULL_RIGHT:
            keyRight = true
            return [.PULL_RIGHT]
            
        case .PRESS_FIRE:
            return [.PRESS_FIRE]
            
        case .PRESS_LEFT:
            return [.PRESS_LEFT]
            
        case .PRESS_RIGHT:
            return [.PRESS_RIGHT]
            
        default:
            fatalError()
        }
    }
    
    // Handles a key release event
    func keyUpEvents(_ macKey: MacKey) -> [GamePadAction] {
        
        var macKey2 = macKey
        macKey2.carbonFlags = 0
        guard let n = keyMap, let direction = prefs.keyMaps[n][macKey2] else { return [] }
        
        loginfo(.events, "keyUpEvents \(direction)")
        
        switch GamePadAction(rawValue: direction) {
            
        case .PULL_UP:
            keyUp = false
            return keyDown ? [.PULL_DOWN] : [.RELEASE_Y]
            
        case .PULL_DOWN:
            keyDown = false
            return keyUp ? [.PULL_UP] : [.RELEASE_Y]
            
        case .PULL_LEFT:
            keyLeft = false
            return keyRight ? [.PULL_RIGHT] : [.RELEASE_X]
            
        case .PULL_RIGHT:
            keyRight = false
            return keyLeft ? [.PULL_LEFT] : [.RELEASE_X]
            
        case .PRESS_FIRE:
            return [.RELEASE_FIRE]
            
        case .PRESS_LEFT:
            return [.RELEASE_LEFT]
            
        case .PRESS_RIGHT:
            return [.RELEASE_RIGHT]
            
        default:
            fatalError()
        }
    }
    
    //
    // Responding to game pad events
    //

    /* Maps an axis value to -1, 0, or 1. Returns nil if the value lies in the
     * hysteresis band between the two thresholds.
     */
    func mapAnalogAxis(value: Int) -> Int? {

        let v = (Double(value) + 32768.0) / 65535.0 * 2.0 - 1.0

        if v < 0 {
            if v < -0.45 { return -1 }
            if v > -0.35 { return 0 }
        } else {
            if v > 0.45 { return 1 }
            if v < 0.35 { return 0 }
        }

        return nil // Dead zone
    }

    func sdlButtonAction(button: Int, down: Bool) {

        var events: [GamePadAction]?

        switch SDLButton(rawValue: button) {

        case .south, .east, .west, .north, .leftShoulder, .rightShoulder:
            events = down ? [.PRESS_FIRE] : [.RELEASE_FIRE]
        case .dpadUp:
            events = down ? [.PULL_UP] : [.RELEASE_Y]
        case .dpadDown:
            events = down ? [.PULL_DOWN] : [.RELEASE_Y]
        case .dpadLeft:
            events = down ? [.PULL_LEFT] : [.RELEASE_X]
        case .dpadRight:
            events = down ? [.PULL_RIGHT] : [.RELEASE_X]
        default:
            break
        }

        let text = "\(GamepadManagerProxy.buttonName(button)) = \(down ? 1 : 0)"
        process(text: text, key: button, events: events)
    }

    func sdlAxisAction(axis: Int, value: Int) {

        guard let v = mapAnalogAxis(value: value) else { return }

        var events: [GamePadAction]?

        switch SDLAxis(rawValue: axis) {

        case .leftX, .rightX:
            events = [-1: [.PULL_LEFT], 0: [.RELEASE_X], 1: [.PULL_RIGHT]][v]
        case .leftY, .rightY:
            events = [-1: [.PULL_UP], 0: [.RELEASE_Y], 1: [.PULL_DOWN]][v]
        default:
            break
        }

        let text = "\(GamepadManagerProxy.axisName(axis)) = \(v)"
        process(text: text, key: 100 + axis, events: events)
    }

    private func process(text: String, key: Int, events: [GamePadAction]?) {

        // Notify the GUI
        if let controller = myAppDelegate.settingsController, controller.isVisible {
            controller.devicesVC?.refreshDeviceEvent(text: text)
        }

        if let events = events {

            // Only proceed if the event is different than the previous one
            if oldEvents[key] != events {

                // Trigger events
                processJoystickEvents(events: events)
                oldEvents[key] = events
            }
        }
    }

    //
    // Emulate events on the C64 side
    //
    
    @discardableResult
    func processJoystickEvents(events: [GamePadAction]) -> Bool {
        
        let emu = manager.controller.emu!

        if port == 0 { for e in events { emu.port1.joystick.trigger(e) } }
        if port == 1 { for e in events { emu.port2.joystick.trigger(e) } }

        // Notify the GUI
        if let controller = myAppDelegate.settingsController, controller.isVisible {
            controller.devicesVC?.refreshDeviceActions(actions: events)
        }

        return events != []
    }
    
    @discardableResult
    func processMouseEvents(events: [GamePadAction]) -> Bool {
        
        let emu = manager.controller.emu!

        if port == 0 { for e in events { emu.port1.mouse.trigger(e) } }
        if port == 1 { for e in events { emu.port2.mouse.trigger(e) } }

        return events != []
    }
    
    func processMouseEvents(delta: NSPoint) {
        
        let emu = manager.controller.emu!

        // Check for a shaking mouse
        emu.port1.mouse.detectShakeRel(delta)

        if port == 0 { emu.port1.mouse.setDxDy(delta) }
        if port == 1 { emu.port2.mouse.setDxDy(delta) }
    }
    
    func processKeyDownEvent(macKey: MacKey) -> Bool {
        
        // Only proceed if a keymap is present
        if keyMap == nil { return false }
        
        // Only proceed if this key is used for emulation
        let events = keyDownEvents(macKey)
        if events.isEmpty { return false }
        
        // Process the events
        processKeyboardEvent(events: events)
        return true
    }
    
    func processKeyUpEvent(macKey: MacKey) -> Bool {
        
        // Only proceed if a keymap is present
        if keyMap == nil { return false }
        
        // Only proceed if this key is used for emulation
        let events = keyUpEvents(macKey)
        if events.isEmpty { return false }
        
        // Process the events
        processKeyboardEvent(events: events)
        return true
    }
    
    func processKeyboardEvent(events: [GamePadAction]) {
        
        let emu = manager.controller.emu!

        if isMouse {
            if port == 0 { for e in events { emu.port1.mouse.trigger(e) } }
            if port == 1 { for e in events { emu.port2.mouse.trigger(e) } }
        } else {
            if port == 0 { for e in events { emu.port1.joystick.trigger(e) } }
            if port == 1 { for e in events { emu.port2.joystick.trigger(e) } }
        }
    }
}
