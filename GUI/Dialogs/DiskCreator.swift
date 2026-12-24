// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import UniformTypeIdentifiers

@MainActor
class DiskCreator: DialogController {

    @IBOutlet weak var icon: NSImageView!
    @IBOutlet weak var capacity: NSPopUpButton!
    @IBOutlet weak var fileSystem: NSPopUpButton!
    @IBOutlet weak var nameLabel: NSTextField!
    @IBOutlet weak var nameField: NSTextField!
    @IBOutlet weak var importLabel: NSTextField!
    @IBOutlet weak var importButton: NSButton!
    @IBOutlet weak var urlField: NSTextField!

    var dos: FSFormat { return fileSystem.selectedTag() == 1 ? .CBM : .NODOS }
    var name: String { return nameField.stringValue }

    var nr = DRIVE8
    var diskType: String!
    var drive: DriveProxy? { emu?.drive(nr) }

    // The folder whose files are copied onto the new disk
    var importURL: URL?
    let myOpenPanel = MyOpenPanel()

    //
    // Starting up
    //

    func showSheet(forDrive nr: Int) {

        self.nr = nr
        super.showAsSheet()
    }

    override func dialogWillShow() {

        super.dialogWillShow()

        if let emu = emu {

            let type = emu.get(.DRV_TYPE, drive: nr)
            switch vc64.DriveType(rawValue: type) {

            case .VC1541, .VC1541C, .VC1541II:
                capacity.lastItem?.title = "5.25\" DD"

            default:
                fatalError()
            }

            fileSystem.selectItem(withTag: 1)
            update()
        }
    }

    override func windowDidLoad() {

    }

    override func dialogDidShow() {

    }

    //
    // Updating the displayed information
    //

    func update() {

        let nodos = fileSystem.selectedTag() == 0

        // Remove the import URL when no file system is selected
        if nodos { importURL = nil }

        // Update icon
        icon.image = NSImage(named: importURL != nil ? "NSFolder" : "disk2")
        urlField.stringValue = importURL?.path ?? ""

        // Hide some controls
        let controls: [NSControl: Bool] = [

            // The core chooses the name if a folder is imported
            nameField: nodos || importURL != nil,
            nameLabel: nodos || importURL != nil,
            importLabel: nodos,
            importButton: nodos
        ]

        for (control, hidden) in controls {
            control.isHidden = hidden
        }
    }

    //
    // Action methods
    //

    @IBAction func capacityAction(_ sender: NSPopUpButton!) {

        update()
    }

    @IBAction func fileSystemAction(_ sender: NSPopUpButton!) {

        update()
    }

    @IBAction func insertAction(_ sender: Any!) {

        do {

            if let url = importURL {
                try drive?.insert(url: url, protected: false)
            } else {
                try drive?.insert(format: dos, name: name)
            }
            parent.mm.clearRecentlyExportedDiskURLs(drive: nr)
            hide()

        } catch {

            parent.showAlert(.cantInsert, error: error, window: window)
        }
    }

    @IBAction func importAction(_ sender: NSButton!) {

        myOpenPanel.configure(types: [ .directory ], prompt: "Import")
        myOpenPanel.panel.canChooseDirectories = true
        myOpenPanel.panel.canChooseFiles = false
        myOpenPanel.open(for: window, { result in

            if result == .OK, let url = self.myOpenPanel.url {

                self.importURL = url
                self.update()
            }
        })
    }
}

//
// Drop view
//

// Accepts a folder that is dropped onto the disk icon
@MainActor
class DiskDropView: NSImageView {

    // Weak, because the dialog owns this view
    @IBOutlet weak var parent: DiskCreator!

    override init(frame frameRect: NSRect) { super.init(frame: frameRect); commonInit() }
    required init?(coder: NSCoder) { super.init(coder: coder); commonInit() }

    func commonInit() {

        registerForDraggedTypes([NSPasteboard.PasteboardType.fileURL])
    }

    override func draggingEntered(_ sender: NSDraggingInfo) -> NSDragOperation {

        if let url = sender.url, url.hasDirectoryPath {

            image = NSImage(named: "NSFolder")
            return .copy
        }

        return NSDragOperation()
    }

    override func draggingExited(_ sender: NSDraggingInfo?) {

        parent.update()
    }

    override func prepareForDragOperation(_ sender: NSDraggingInfo) -> Bool {

        return true
    }

    override func performDragOperation(_ sender: NSDraggingInfo) -> Bool {

        if let url = sender.url, url.hasDirectoryPath {

            parent.importURL = url
            if parent.fileSystem.selectedTag() == 0 { parent.fileSystem.selectItem(withTag: 1) }
            return true
        }

        return false
    }

    override func concludeDragOperation(_ sender: NSDraggingInfo?) {

        parent.update()
    }
}
