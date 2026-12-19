// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class DevicesSettingsViewController: SettingsViewController {

    @IBOutlet weak var selector: NSSegmentedControl!

    // Property Box
    @IBOutlet weak var infoBox: NSBox!
    @IBOutlet weak var infoBoxTitle: NSTextField!
    @IBOutlet weak var deviceName: NSTextField!
    @IBOutlet weak var deviceType: NSTextField!
    @IBOutlet weak var version: NSTextField!
    @IBOutlet weak var vendorID: NSTextField!
    @IBOutlet weak var productID: NSTextField!
    @IBOutlet weak var connection: NSTextField!
    @IBOutlet weak var mappingSource: NSTextField!
    @IBOutlet weak var instanceID: NSTextField!
    @IBOutlet weak var guidText: NSTextField!

    // Controller
    @IBOutlet weak var image: NSImageView!
    @IBOutlet weak var action: NSTextField!
    @IBOutlet weak var action2: NSTextField!
    @IBOutlet weak var hidEvent: NSTextField!
    @IBOutlet weak var hidMapping: NSTextView!
    @IBOutlet weak var hidMappingScrollView: NSScrollView!

    var pad: GamePad? { return gamePadManager?.gamePads[selector.selectedTag()] }
    var backend: GamepadBackend { return myAppDelegate.gamepads }

    func property(_ key: String) -> String {
        return pad?.property(key: key) ?? "-"
    }

    // Translates SDL's controller family into a readable name
    func typeDescription(_ type: String) -> String {

        let names = [
            "xbox360": "Xbox 360", "xboxone": "Xbox One",
            "ps3": "PlayStation 3", "ps4": "PlayStation 4", "ps5": "PlayStation 5",
            "switchpro": "Switch Pro", "joyconleft": "Joy-Con (L)",
            "joyconright": "Joy-Con (R)", "joyconpair": "Joy-Con Pair",
            "gamecube": "GameCube", "standard": "Standard"
        ]
        return names[type] ?? (type.isEmpty ? "Generic" : type)
    }

    func mappingDescription(_ info: GamepadInfoProxy) -> String {

        if backend.overrides[info.guid] != nil { return "Custom" }
        return info.known ? "Built-in" : "Generic"
    }

    //
    // Methods from SettingsViewController
    //

    override func activate() {

        action.stringValue = ""
        action2.stringValue = ""
        hidEvent.stringValue = ""

        refresh()
    }

    override func refresh() {

        super.refresh()

        // Device properties
        if let info = pad?.sdlInfo {

            deviceName.stringValue = info.name
            deviceType.stringValue = typeDescription(info.type)
            version.stringValue = "\(info.productVersion)"
            vendorID.stringValue = "\(info.vendorId)"
            productID.stringValue = "\(info.productId)"
            connection.stringValue = info.connection.isEmpty ? "-" : info.connection.capitalized
            mappingSource.stringValue = mappingDescription(info)
            instanceID.stringValue = "\(info.padId)"
            guidText.stringValue = info.guid

        } else {

            deviceName.stringValue = property(kIOHIDProductKey)
            deviceType.stringValue = pad?.isMouse == true ? "Mouse" : "-"
            version.stringValue = property(kIOHIDVersionNumberKey)
            vendorID.stringValue = property(kIOHIDVendorIDKey)
            productID.stringValue = property(kIOHIDProductIDKey)
            connection.stringValue = property(kIOHIDTransportKey)
            mappingSource.stringValue = "-"
            instanceID.stringValue = "-"
            guidText.stringValue = "-"
        }
        guidText.toolTip = guidText.stringValue

        // Controller mapping (shown with one assignment per line)
        hidMapping.focusRingType = .none
        if let info = pad?.sdlInfo, hidMapping.window?.firstResponder !== hidMapping {
            hidMapping.string = info.mapping.split(separator: ",").joined(separator: ",\n")
        }

        // Information messages
        if pad == nil {
            infoBoxTitle.stringValue = "Not connected"
            infoBoxTitle.textColor = .secondaryLabelColor
        } else if pad?.sdlId != nil && pad?.isKnown == false {
            infoBoxTitle.stringValue = "This device is not known to the emulator. It may or may not work."
            infoBoxTitle.textColor = .warning
        } else {
            infoBoxTitle.stringValue = ""
            infoBoxTitle.textColor = .secondaryLabelColor
        }

        // Hide some controls
        let hide = pad == nil || pad?.isMouse == true
        image.isHidden = hide
        hidMappingScrollView.isHidden = hide
        hidEvent.isHidden = hide
        action.isHidden = hide
        action2.isHidden = hide
    }

    func refreshDeviceEvent(text: String) {

        hidEvent?.stringValue = text
    }

    func refreshDeviceActions(actions: [GamePadAction]) {

        var activity = "", activity2 = ""

        func add(_ str: String) {
            if activity == "" { activity += str } else { activity2 += str }
        }

        if actions.contains(.PULL_UP) { add(" Pull Up ") }
        if actions.contains(.PULL_DOWN) { add(" Pull Down ") }
        if actions.contains(.PULL_RIGHT) { add(" Pull Right ") }
        if actions.contains(.PULL_LEFT) { add(" Pull Left ") }
        if actions.contains(.PRESS_FIRE) { add(" Press Fire ") }
        if actions.contains(.RELEASE_X) { add(" Release X Axis ") }
        if actions.contains(.RELEASE_Y) { add(" Release Y Axis ") }
        if actions.contains(.RELEASE_XY) { add(" Release Axis ") }
        if actions.contains(.RELEASE_FIRE) { add(" Release Fire ") }

        action?.stringValue = activity
        action2?.stringValue = activity2
    }

    //
    // Action methods (Misc)
    //

    @IBAction func selectDeviceAction(_ sender: Any!) {

        hidEvent.stringValue = ""
        action.stringValue = ""
        action2.stringValue = ""
        refresh()
    }

    //
    // Presets and Saving
    //
    
    override func preset(tag: Int) {

        // Remove all user-defined mappings
        backend.reset()

        refresh()
    }

    override func save() {

        pref.saveDevicesUserDefaults()
        backend.save()
    }
}

extension DevicesSettingsViewController : NSTextViewDelegate {

    func textDidChange(_ notification: Notification) {

        if let textView = notification.object as? NSTextView, let id = pad?.sdlId {

            // Join the lines to a single mapping string
            var mapping = textView.string.components(separatedBy: .newlines).joined()
            mapping = mapping.trimmingCharacters(in: .whitespaces)

            // Register the mapping as an override (takes effect immediately)
            backend.setMapping(id: id, mapping: mapping)
            refresh()
        }
    }
}
