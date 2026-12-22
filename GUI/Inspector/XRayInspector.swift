// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class XRayInspector: Inspector {

    // Outlets
    @IBOutlet weak var xrayMode: NSPopUpButton!

    @IBOutlet weak var xrayChannel0: NSButton!
    @IBOutlet weak var xrayChannel1: NSButton!
    @IBOutlet weak var xrayChannel2: NSButton!
    @IBOutlet weak var xrayChannel3: NSButton!
    @IBOutlet weak var xrayChannel4: NSButton!
    @IBOutlet weak var xrayChannel5: NSButton!
    @IBOutlet weak var xrayChannel6: NSButton!
    @IBOutlet weak var xrayChannel7: NSButton!
    @IBOutlet weak var xrayChannel8: NSButton!
    @IBOutlet weak var xrayChannel9: NSButton!
    @IBOutlet weak var xrayChannel10: NSButton!

    @IBOutlet weak var xrayColor0: NSColorWell!
    @IBOutlet weak var xrayColor1: NSColorWell!
    @IBOutlet weak var xrayColor2: NSColorWell!
    @IBOutlet weak var xrayColor3: NSColorWell!
    @IBOutlet weak var xrayColor4: NSColorWell!
    @IBOutlet weak var xrayColor5: NSColorWell!
    @IBOutlet weak var xrayColor6: NSColorWell!
    @IBOutlet weak var xrayColor7: NSColorWell!
    @IBOutlet weak var xrayColor8: NSColorWell!
    @IBOutlet weak var xrayColor9: NSColorWell!
    @IBOutlet weak var xrayColor10: NSColorWell!

    @IBOutlet weak var xrayOverlay: NSButton!
    @IBOutlet weak var xrayDisplayMode: NSPopUpButton!
    @IBOutlet weak var xrayOpacity: NSSlider!
    @IBOutlet weak var xrayGPU: NSButton!

    @IBOutlet weak var xrayZoomOut: NSButton!
    @IBOutlet weak var xrayChannelBox: NSBox!

    @IBOutlet weak var xrayDmaView: DmaView!

    // The DMA channels (same order as MemAccess)
    static let channelNames = [ "Refresh cycles", "Idle reads", "Character accesses",
                                "Graphics accesses", "Sprite-pointer accesses", "Sprite-data accesses" ]

    // The layers that can be cut out. Row n uses color n.
    static let layers: [(String, Int)] = [ ("Sprite 0", 0x01), ("Sprite 1", 0x02), ("Sprite 2", 0x04),
                                           ("Sprite 3", 0x08), ("Sprite 4", 0x10), ("Sprite 5", 0x20),
                                           ("Sprite 6", 0x40), ("Sprite 7", 0x80), ("Border", 0x800),
                                           ("Foreground", 0x400), ("Background", 0x200) ]

    var channels: [NSButton] {
        [xrayChannel0, xrayChannel1, xrayChannel2, xrayChannel3, xrayChannel4, xrayChannel5,
         xrayChannel6, xrayChannel7, xrayChannel8, xrayChannel9, xrayChannel10]
    }

    var colors: [NSColorWell] {
        [xrayColor0, xrayColor1, xrayColor2, xrayColor3, xrayColor4, xrayColor5,
         xrayColor6, xrayColor7, xrayColor8, xrayColor9, xrayColor10]
    }

    override var displayedPanel: Panel { return .xray }

    func channelOption(_ nr: Int) -> Opt { Opt(rawValue: Opt.XRAY_DMA_CHANNEL0.rawValue + nr)! }
    func colorOption(_ nr: Int) -> Opt { Opt(rawValue: Opt.XRAY_COLOR0.rawValue + nr)! }

    override func refreshPanel(count: Int, full: Bool) {

        if full, let emu = emu {

            let config = emu.xray.getConfig()
            let dma = config.mode == XRayMode.XRAY_DMA
            let layers = config.mode == XRayMode.XRAY_LAYERS
            let enabled = config.mode != XRayMode.XRAY_NONE
            let cut = Int(config.cutLayers)

            xrayMode.selectItem(withTag: config.mode.rawValue)

            // The rows show the DMA channels or the layers. Both share the colors.
            let rows = dma ? XRayInspector.channelNames.count : layers ? XRayInspector.layers.count : 0
            for (nr, button) in channels.enumerated() {

                button.isHidden = nr >= rows
                colors[nr].isHidden = nr >= rows
                if nr >= rows { continue }

                if dma {
                    button.title = XRayInspector.channelNames[nr]
                    button.state = emu.get(channelOption(nr)) != 0 ? .on : .off
                } else {
                    button.title = XRayInspector.layers[nr].0
                    button.state = cut & XRayInspector.layers[nr].1 != 0 ? .on : .off
                }
                colors[nr].setColor(UInt32(truncatingIfNeeded: emu.get(colorOption(nr))))
            }

            // The channels only exist in the DMA debugger and the layer inspector
            xrayChannelBox.isHidden = !dma && !layers
            xrayChannelBox.title = layers ? "Cut Layers" : "DMA Channels"

            xrayOverlay.state = config.dmaOverlay ? .on : .off
            xrayOverlay.isEnabled = enabled
            xrayDisplayMode.selectItem(withTag: config.dmaDisplayMode.rawValue)
            xrayDisplayMode.isEnabled = enabled && config.dmaOverlay
            xrayOpacity.integerValue = Int(config.dmaOpacity)
            xrayOpacity.isEnabled = xrayDisplayMode.isEnabled
            xrayGPU.state = config.compositor == XRayCompositor.GPU ? .on : .off
            xrayGPU.isEnabled = xrayDisplayMode.isEnabled
            xrayZoomOut.state = parent.renderer.canvas.zoomedOut ? .on : .off
        }

        xrayDmaView.update()
    }

    //
    // Action methods
    //

    @IBAction func modeAction(_ sender: NSPopUpButton!) {

        emu?.setAsync(.XRAY_MODE, value: sender.selectedTag())
    }

    @IBAction func channelAction(_ sender: NSButton!) {

        guard let emu = emu else { return }

        let config = emu.xray.getConfig()

        if config.mode == XRayMode.XRAY_LAYERS {

            let cut = Int(config.cutLayers)
            let mask = XRayInspector.layers[sender.tag].1
            emu.setAsync(.VICII_CUT_LAYERS, value: sender.state == .on ? cut | mask : cut & ~mask)

        } else {

            emu.setAsync(channelOption(sender.tag), enable: sender.state == .on)
        }
    }

    @IBAction func colorAction(_ sender: NSColorWell!) {

        let r = Int((sender.color.redComponent * 255.0).rounded())
        let g = Int((sender.color.greenComponent * 255.0).rounded())
        let b = Int((sender.color.blueComponent * 255.0).rounded())
        let bgr = (b << 16) | (g << 8) | (r << 0)

        emu?.setAsync(colorOption(sender.tag), value: bgr)
    }

    @IBAction func overlayAction(_ sender: NSButton!) {

        emu?.setAsync(.XRAY_OVERLAY, enable: sender.state == .on)
    }

    @IBAction func displayModeAction(_ sender: NSPopUpButton!) {

        emu?.setAsync(.XRAY_OVERLAY_STYLE, value: sender.selectedTag())
    }

    @IBAction func opacityAction(_ sender: NSSlider!) {

        emu?.setAsync(.XRAY_OVERLAY_OPACITY, value: sender.integerValue)
    }

    @IBAction func gpuAction(_ sender: NSButton!) {

        let compositor = sender.state == .on ? XRayCompositor.GPU : XRayCompositor.CPU
        emu?.setAsync(.XRAY_COMPOSITOR, value: compositor.rawValue)
    }

    // Shows the entire texture, including the blank areas
    @IBAction func zoomOutAction(_ sender: NSButton!) {

        parent.renderer.canvas.zoomedOut = sender.state == .on
        if sender.state == .on {
            parent.renderer.zoomTextureOut()
        } else {
            parent.renderer.zoomTextureIn()
        }
    }
}
