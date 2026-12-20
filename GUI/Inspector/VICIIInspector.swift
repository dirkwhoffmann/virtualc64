// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class VICIIInspector: Inspector {

    // Outlets
    @IBOutlet weak var vicYCounter: NSTextField!
    @IBOutlet weak var vicXCounter: NSTextField!
    @IBOutlet weak var vicVC: NSTextField!
    @IBOutlet weak var vicVCBase: NSTextField!
    @IBOutlet weak var vicRC: NSTextField!
    @IBOutlet weak var vicVMLI: NSTextField!
    @IBOutlet weak var vicCtrl1: NSTextField!
    @IBOutlet weak var vicCtrl2: NSTextField!
    @IBOutlet weak var vicDy: NSTextField!
    @IBOutlet weak var vicDx: NSTextField!
    @IBOutlet weak var vicDenBit: NSButton!
    @IBOutlet weak var vicBadLine: NSButton!
    @IBOutlet weak var vicDisplayState: NSButton!
    @IBOutlet weak var vicVBlank: NSButton!
    @IBOutlet weak var vicScreenGeometry: NSPopUpButton!
    @IBOutlet weak var vicVFlop: NSButton!
    @IBOutlet weak var vicHFlop: NSButton!
    @IBOutlet weak var vicDisplayMode: NSPopUpButton!
    @IBOutlet weak var vicBorderColor: NSColorWell!
    @IBOutlet weak var vicBgColor0: NSColorWell!
    @IBOutlet weak var vicBgColor1: NSColorWell!
    @IBOutlet weak var vicBgColor2: NSColorWell!
    @IBOutlet weak var vicBgColor3: NSColorWell!
    @IBOutlet weak var vicMemSelect: NSTextField!
    @IBOutlet weak var vicUltimax: NSButton!
    @IBOutlet weak var vicMemoryBankAddr: NSPopUpButton!
    @IBOutlet weak var vicScreenMemoryAddr: NSPopUpButton!
    @IBOutlet weak var vicCharMemoryAddr: NSPopUpButton!
    @IBOutlet weak var vicIrqRasterline: NSTextField!
    @IBOutlet weak var vicImr: NSTextField!
    @IBOutlet weak var vicImrLP: NSButton!
    @IBOutlet weak var vicImrSS: NSButton!
    @IBOutlet weak var vicImrSB: NSButton!
    @IBOutlet weak var vicImrRaster: NSButton!
    @IBOutlet weak var vicIrr: NSTextField!
    @IBOutlet weak var vicIrrIrq: NSButton!
    @IBOutlet weak var vicIrrLP: NSButton!
    @IBOutlet weak var vicIrrSS: NSButton!
    @IBOutlet weak var vicIrrSB: NSButton!
    @IBOutlet weak var vicIrrRaster: NSButton!
    @IBOutlet weak var latchedLPX: NSTextField!
    @IBOutlet weak var latchedLPY: NSTextField!
    @IBOutlet weak var vicLpLine: NSButton!
    @IBOutlet weak var vicLpIrqHasOccurred: NSButton!
    
    @IBOutlet weak var sprSelector: NSSegmentedControl!
    @IBOutlet weak var sprX: NSTextField!
    @IBOutlet weak var sprY: NSTextField!
    @IBOutlet weak var sprEnabled: NSButton!
    @IBOutlet weak var sprExpandX: NSButton!
    @IBOutlet weak var sprExpandY: NSButton!
    @IBOutlet weak var sprPriority: NSButton!
    @IBOutlet weak var sprMulticolor: NSButton!
    @IBOutlet weak var sprSSCollision: NSButton!
    @IBOutlet weak var sprSBCollision: NSButton!
    @IBOutlet weak var sprColor: NSColorWell!
    @IBOutlet weak var sprExtra1: NSColorWell!
    @IBOutlet weak var sprExtra2: NSColorWell!

    @IBOutlet weak var cutEnable: NSButton!
    @IBOutlet weak var cutBorder: NSButton!
    @IBOutlet weak var cutForeground: NSButton!
    @IBOutlet weak var cutBackground: NSButton!
    @IBOutlet weak var cutSprites: NSButton!
    @IBOutlet weak var cutSprite0: NSButton!
    @IBOutlet weak var cutSprite1: NSButton!
    @IBOutlet weak var cutSprite2: NSButton!
    @IBOutlet weak var cutSprite3: NSButton!
    @IBOutlet weak var cutSprite4: NSButton!
    @IBOutlet weak var cutSprite5: NSButton!
    @IBOutlet weak var cutSprite6: NSButton!
    @IBOutlet weak var cutSprite7: NSButton!
    @IBOutlet weak var cutOpacity: NSSlider!

    // Cached state
    var vicInfo: vc64.VICIIInfo!
    var sprInfo: vc64.SpriteInfo!

    override var displayedPanel: Panel { return .vicii }

    override func refreshPanel(count: Int, full: Bool) {

        refreshVIC(count: count, full: full)
    }
    
    private var selectedSprite: Int { return sprSelector.indexOfSelectedItem }

    private func cacheVIC() {

        if let emu = emu {

            vicInfo = emu.paused ? emu.vic.info : emu.vic.cachedInfo
            sprInfo = emu.vic.getSpriteInfo(selectedSprite)
        }
    }
    
    func refreshVIC(count: Int = 0, full: Bool = false) {

        if let emu = emu {
            
            cacheVIC()

            if full {

                vicYCounter.assignFormatter(fmt9, alignment: .right)
                vicXCounter.assignFormatter(fmt9, alignment: .right)
                vicVC.assignFormatter(fmt10, alignment: .right)
                vicVCBase.assignFormatter(fmt10, alignment: .right)
                vicRC.assignFormatter(fmt3, alignment: .right)
                vicVMLI.assignFormatter(fmt6, alignment: .right)
                vicCtrl1.assignFormatter(fmt8, alignment: .right)
                vicCtrl2.assignFormatter(fmt8, alignment: .right)
                vicDy.assignFormatter(fmt3, alignment: .right)
                vicDx.assignFormatter(fmt3, alignment: .right)
                vicMemSelect.assignFormatter(fmt8, alignment: .right)
                vicIrqRasterline.assignFormatter(fmt8, alignment: .right)
                vicImr.assignFormatter(fmt8, alignment: .right)
                vicIrr.assignFormatter(fmt8, alignment: .right)
                latchedLPX.assignFormatter(fmt8, alignment: .right)
                latchedLPY.assignFormatter(fmt8, alignment: .right)
                sprX.assignFormatter(fmt9, alignment: .right)
                sprY.assignFormatter(fmt9, alignment: .right)
            }

            vicYCounter.integerValue = Int(vicInfo.yCounter)
            vicXCounter.integerValue = Int(vicInfo.xCounter)
            vicVC.integerValue = Int(vicInfo.vc)
            vicVCBase.integerValue = Int(vicInfo.vcBase)
            vicRC.integerValue = Int(vicInfo.rc)
            vicVMLI.integerValue = Int(vicInfo.vmli)
            vicCtrl1.integerValue = Int(vicInfo.ctrl1)
            vicCtrl2.integerValue = Int(vicInfo.ctrl2)
            vicDy.integerValue = Int(vicInfo.dx)
            vicDx.integerValue = Int(vicInfo.dy)
            vicDenBit.state = vicInfo.denBit ? .on : .off
            vicBadLine.state = vicInfo.badLine ? .on : .off
            vicDisplayState.state = vicInfo.displayState ? .on : .off
            vicVBlank.state = vicInfo.vblank ? .on : .off
            vicScreenGeometry.selectItem(withTag: Int(vicInfo.screenGeometry.rawValue))
            vicVFlop.state = vicInfo.frameFF.vertical ? .on : .off
            vicHFlop.state = vicInfo.frameFF.main ? .on : .off
            vicDisplayMode.selectItem(withTag: Int(vicInfo.displayMode.rawValue))
            vicBorderColor.color = emu.vic.color(Int(vicInfo.borderColor))
            vicBgColor0.color = emu.vic.color(Int(vicInfo.bgColor0))
            vicBgColor1.color = emu.vic.color(Int(vicInfo.bgColor1))
            vicBgColor2.color = emu.vic.color(Int(vicInfo.bgColor2))
            vicBgColor3.color = emu.vic.color(Int(vicInfo.bgColor3))
            vicMemSelect.integerValue = Int(vicInfo.memSelect)
            vicUltimax.state = vicInfo.ultimax ? .on : .off
            vicMemoryBankAddr.selectItem(withTag: Int(vicInfo.memoryBankAddr))
            vicScreenMemoryAddr.selectItem(withTag: Int(vicInfo.screenMemoryAddr))
            vicCharMemoryAddr.selectItem(withTag: Int(vicInfo.charMemoryAddr))
            vicIrqRasterline.integerValue = Int(vicInfo.irqLine)
            vicImr.integerValue = Int(vicInfo.imr)
            vicImrLP.state = (vicInfo.imr & 0b1000) != 0 ? .on : .off
            vicImrSS.state = (vicInfo.imr & 0b0100) != 0 ? .on : .off
            vicImrSB.state = (vicInfo.imr & 0b0010) != 0 ? .on : .off
            vicImrRaster.state = (vicInfo.imr & 0b0001) != 0 ? .on : .off
            vicIrr.integerValue = Int(vicInfo.irr)
            vicIrrIrq.state = (vicInfo.irr & 0b10000000) != 0 ? .on : .off
            vicIrrLP.state = (vicInfo.irr & 0b1000) != 0 ? .on : .off
            vicIrrSS.state = (vicInfo.irr & 0b0100) != 0 ? .on : .off
            vicIrrSB.state = (vicInfo.irr & 0b0010) != 0 ? .on : .off
            vicIrrRaster.state = (vicInfo.irr & 0b0001) != 0 ? .on : .off
            latchedLPX.integerValue = Int(vicInfo.latchedLPX)
            latchedLPY.integerValue = Int(vicInfo.latchedLPY)
            vicLpLine.state = vicInfo.lpLine ? .on : .off
            vicLpIrqHasOccurred.state = vicInfo.lpIrqHasOccurred ? .on : .off

            sprX.integerValue = Int(sprInfo.x)
            sprY.integerValue = Int(sprInfo.y)
            sprEnabled.state = sprInfo.enabled ? .on : .off
            sprExpandX.state = sprInfo.expandX ? .on : .off
            sprExpandY.state = sprInfo.expandY ? .on : .off
            sprPriority.state = sprInfo.priority ? .on : .off
            sprMulticolor.state = sprInfo.multicolor ? .on : .off
            sprSSCollision.state = sprInfo.ssCollision ? .on : .off
            sprSBCollision.state = sprInfo.sbCollision ? .on : .off
            sprColor.color = emu.vic.color(Int(sprInfo.color))
            sprExtra1.color = emu.vic.color(Int(sprInfo.extraColor1))
            sprExtra2.color = emu.vic.color(Int(sprInfo.extraColor2))
            
            // Stencils (the layer scan of the X-ray debugger)
            let layers = config.vicCutLayers
            let dma = emu.xray.getConfig()
            let enabled = dma.mode == XRayMode.XRAY_LAYERS
            cutEnable.state = enabled ? .on : .off
            cutBorder.state = (layers & 0x800) != 0 ? .on : .off
            cutForeground.state = (layers & 0x400) != 0 ? .on : .off
            cutBackground.state = (layers & 0x200) != 0 ? .on : .off
            cutSprites.state = (layers & 0xFF) == 0xFF ? .on : .off
            cutSprite7.state = (layers & 0x80) != 0 ? .on : .off
            cutSprite6.state = (layers & 0x40) != 0 ? .on : .off
            cutSprite5.state = (layers & 0x20) != 0 ? .on : .off
            cutSprite4.state = (layers & 0x10) != 0 ? .on : .off
            cutSprite3.state = (layers & 0x08) != 0 ? .on : .off
            cutSprite2.state = (layers & 0x04) != 0 ? .on : .off
            cutSprite1.state = (layers & 0x02) != 0 ? .on : .off
            cutSprite0.state = (layers & 0x01) != 0 ? .on : .off
            cutOpacity.integerValue = Int(dma.dmaOpacity)

            cutOpacity.isEnabled = enabled
            cutBorder.isEnabled = enabled
            cutForeground.isEnabled = enabled
            cutBackground.isEnabled = enabled
            cutSprites.isEnabled = enabled
            cutSprite7.isEnabled = enabled
            cutSprite6.isEnabled = enabled
            cutSprite5.isEnabled = enabled
            cutSprite4.isEnabled = enabled
            cutSprite3.isEnabled = enabled
            cutSprite2.isEnabled = enabled
            cutSprite1.isEnabled = enabled
            cutSprite0.isEnabled = enabled
        }
    }
    
    @IBAction func selectSpriteAction(_ sender: Any!) {

        fullRefresh()
    }
    
    //
    // Action methods
    //
        
    @IBAction func cutOpacityAction(_ sender: NSSlider!) {
        
        // The opacity is the one of the X-ray overlay
        emu?.setAsync(.XRAY_OVERLAY_OPACITY, value: sender.integerValue)
    }
    
    func addLayer(_ mask: Int) {
        config.vicCutLayers = config.vicCutLayers | mask
    }
    func removeLayer(_ mask: Int) {
        config.vicCutLayers = config.vicCutLayers & ~mask
    }

    @IBAction func cutEnableAction(_ sender: NSButton!) {

        // Cutting layers is the layer scan of the X-ray debugger
        if sender.state == .on {
            emu?.setAsync(.XRAY_MODE, value: XRayMode.XRAY_LAYERS.rawValue)
            emu?.setAsync(.XRAY_OVERLAY, enable: true)
        } else {
            emu?.setAsync(.XRAY_MODE, value: XRayMode.XRAY_NONE.rawValue)
        }
    }
    
    @IBAction func cutBorderAction(_ sender: NSButton!) {
    
        if sender.state == .on { addLayer(0x800) } else { removeLayer(0x800) }
    }

    @IBAction func cutForegroundAction(_ sender: NSButton!) {
    
        if sender.state == .on { addLayer(0x400) } else { removeLayer(0x400) }
    }

    @IBAction func cutBackgroundAction(_ sender: NSButton!) {
    
        if sender.state == .on { addLayer(0x200) } else { removeLayer(0x200) }
    }

    @IBAction func cutSpritesAction(_ sender: NSButton!) {
    
        // Selects or deselects all sprites
        if sender.state == .on { addLayer(0xFF) } else { removeLayer(0xFF) }
    }

    @IBAction func cutSingleSpriteAction(_ sender: NSButton!) {
    
        let sprite = sender.tag
        if sender.state == .on { addLayer(1 << sprite) } else { removeLayer(1 << sprite) }
    }
}
