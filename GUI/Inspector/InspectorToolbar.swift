// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

extension NSToolbarItem.Identifier {

    static let progress = NSToolbarItem.Identifier("Inspector.Progress")
    static let execution = NSToolbarItem.Identifier("Inspector.Execution")
    static let format = NSToolbarItem.Identifier("Inspector.Format")
}

@MainActor
class InspectorToolbar: NSToolbar, NSToolbarDelegate {

    var inspector: Inspector!
    var controller: MyController { inspector.parent }
    var emu: EmulatorProxy! { controller.emu! }

    var progress: MyToolbarItem!
    var execution: MyToolbarItemGroup!
    var format: MyToolbarMenuItem!

    // Set to true to gray out all toolbar items
    var globalDisable = false

    init() {

        super.init(identifier: "InspectorToolbar")
        self.delegate = self
        self.allowsUserCustomization = false
        self.displayMode = .iconOnly
    }

    override init(identifier: NSToolbar.Identifier) {

        super.init(identifier: identifier)
        self.delegate = self
        self.allowsUserCustomization = false
        self.displayMode = .iconOnly
    }

    convenience init(inspector: Inspector) {

        self.init(identifier: "InspectorToolbar")
        self.inspector = inspector
    }

    func toolbarAllowedItemIdentifiers(_ toolbar: NSToolbar) -> [NSToolbarItem.Identifier] {

        return toolbarDefaultItemIdentifiers(toolbar)
    }

    func toolbarDefaultItemIdentifiers(_ toolbar: NSToolbar) -> [NSToolbarItem.Identifier] {

        // The space keeps macOS from merging the counter and the format button
        return [ .execution,
                 .flexibleSpace,
                 .progress,
                 .space,
                 .format ]
    }

    func toolbar(_ toolbar: NSToolbar,
                 itemForItemIdentifier itemIdentifier: NSToolbarItem.Identifier,
                 willBeInsertedIntoToolbar flag: Bool) -> NSToolbarItem? {

        switch itemIdentifier {

        case .progress:

            progress = MyToolbarItem(identifier: .progress,
                                     image: nil,
                                     action: nil,
                                     target: self,
                                     size: CGSize(width: 128, height: 26),
                                     label: "Progress")
            return progress


        case .execution:

            let images: [Symbol] = [

                .pause,
                .stepInto,
                .stepOver,
                .stepCycle,
                .stepLine,
                .stepFrame
            ]

            let actions: [Selector] = [

                #selector(pauseAction),
                #selector(stepIntoAction),
                #selector(stepOverAction),
                #selector(stepCycleAction),
                #selector(finishLineAction),
                #selector(finishFrameAction)
            ]

            execution = MyToolbarItemGroup(identifier: .execution,
                                           images: images,
                                           actions: actions,
                                           target: self,
                                           label: "Execution")
            return execution

        case .format:

            let menuItems = [ (Symbol.bulletlist, "Hexadecimal", 0),
                              (Symbol.bulletlist, "Hexadecimal, zero padded", 1),
                              (Symbol.bulletlist, "Decimal", 2),
                              (Symbol.bulletlist, "Decimal, zero padded", 3) ]

            format = MyToolbarMenuItem(identifier: .format,
                                       menuItems: menuItems,
                                       image: .bulletlist,
                                       action: #selector(formatAction(_:)),
                                       target: self,
                                       label: "Format")
            return format

        default:
            return nil
        }
    }

    override func validateVisibleItems() {

    }

    func updateToolbar(full: Bool) {

        let info = emu.c64.info

        let frame = info.frame
        let vpos = info.vpos
        let hpos = info.hpos

        if full {

            progress.button(at: 0)?.font = NSFont.monospacedSystemFont(ofSize: 14, weight: .regular)

            // Take care of the global disable flag
            for item in items { item.isEnabled = !globalDisable }

            if emu.running {

                execution.setToolTip("Pause", forSegment: 0)
                execution.setImage(Symbol.get(.pause), forSegment: 0)

            } else {

                execution.setToolTip("Run", forSegment: 0)
                execution.setImage(Symbol.get(.play), forSegment: 0)
            }
        }

        var format = ""
        if inspector.hex {
            format = inspector.padding ? "%X:%03X:%03X" : "%X:%X:%X"
        } else {
            format = inspector.padding ? "%d:%03d:%03d" : "%d:%d:%d"
        }
        progress.button(at: 0)?.title = String(format: format, frame, vpos, hpos)
    }

    //
    // Action methods
    //

    @objc private func execAction(_ sender: NSSegmentedControl) {

        switch sender.selectedSegment {

        case 0: emu.running ? emu.pauseAsync() : try? emu.runAsync()
        case 1: emu.stepOver()
        case 2: emu.stepInto()
        case 3: emu.stepCycle()
        case 4: emu.finishLine()
        case 5: emu.finishFrame()

        default:
            fatalError()
        }
    }

    @objc private func pauseAction() {

        emu.running ? emu.pauseAsync() : try? emu.runAsync()
    }

    @objc private func stepOverAction() {

        emu.stepOver()
    }

    @objc private func stepIntoAction() {

        emu.stepInto()
    }

    @objc private func stepCycleAction() {

        emu.stepCycle()
    }

    @objc private func finishLineAction() {

        emu.finishLine()
    }

    @objc private func finishFrameAction() {

        emu.finishFrame()
    }

    @objc private func formatAction(_ sender: NSMenuItem) {

        inspector.format = sender.tag
    }}

extension NSWindow {

    // Adds the toolbar without changing the size of the content view
    func addInspectorToolbar(_ toolbar: NSToolbar) {

        guard let size = contentView?.frame.size else { return }
        let top = frame.maxY

        // Choose the style first, or the window grows for a tall toolbar
        titleVisibility = .hidden
        toolbarStyle = .unifiedCompact
        self.toolbar = toolbar

        // Restore the content size and keep the title bar in place
        setContentSize(size)
        setFrameTopLeftPoint(NSPoint(x: frame.minX, y: top))
    }
}
