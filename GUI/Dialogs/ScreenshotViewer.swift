// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class ScreenshotViewer: DialogController {
    
    var now: Date!

    @IBOutlet weak var carousel: iCarousel!
    @IBOutlet weak var actionButton: NSButton!
    @IBOutlet weak var finderLabel: NSTextField!
    @IBOutlet weak var finderButton: NSButton!
    @IBOutlet weak var itemLabel: NSTextField!
    @IBOutlet weak var text1: NSTextField!
    @IBOutlet weak var text2: NSTextField!

    // The screenshots stored in the RVM, oldest first
    var screenshots: [Screenshot] = []
    
    // Computed variables
    var myDocument: MyDocument { return parent.mydocument! }
    var currentItem: Int { return carousel.currentItemIndex }
    var lastItem: Int { return screenshots.count - 1 }
    var empty: Bool { return screenshots.count == 0 }

    func loadScreenshots() {

        loginfo(.media)

        screenshots = myDocument.screenshots.compactMap { Screenshot(from: $0) }
        loginfo(.media, "\(screenshots.count) screenshots loaded")
    }
    
    override func dialogWillShow() {
        
        loadScreenshots()
    }
    
    override func dialogDidShow() {

        now = Date()
        
        updateLabels()
        
        self.carousel.type = iCarouselType.coverFlow
        self.carousel.isHidden = false
        self.updateCarousel(goto: self.lastItem, animated: false)
    }
    
    func updateLabels() {

        carousel.isHidden = false
        itemLabel.isHidden = empty
        text1.isHidden = false
        text2.isHidden = false

        itemLabel.stringValue = "\(currentItem + 1) / \(screenshots.count)"

        actionButton.image = NSImage(named: "trashTemplate")
        actionButton.toolTip = "Delete screenshot"
        actionButton.isHidden = empty
        finderLabel.isHidden = empty
        finderButton.isHidden = empty

        var label1 = "No screenshots available"
        var label2 = ""
        
        if currentItem >= 0 && currentItem < screenshots.count {
            let screenshot = screenshots[currentItem]
            label1 = screenshot.description
            label2 = screenshot.sizeString + " pixels"
        }
        
        text1.stringValue = label1
        text2.stringValue = label2
    }
   
    func updateCarousel(goto item: Int, animated: Bool) {
        
        carousel.reloadData()
        
        let index = min(item, lastItem)
        if index >= 0 { carousel.scrollToItem(at: index, animated: animated) }
        
        carousel.layOutItemViews()
        updateLabels()
    }

    func updateCarousel(animated: Bool = false) {
        
        updateCarousel(goto: -1, animated: animated)
    }

    @IBAction func selectorAction(_ sender: NSSegmentedControl!) {
                
        updateCarousel(goto: Int.max, animated: false)
    }
    
    @IBAction func deleteAction(_ sender: NSButton!) {
        
        guard screenshots.indices.contains(currentItem) else { return }

        // The screenshot is deleted right away
        if let uuid = screenshots[currentItem].uuid {

            do {
                try myDocument.removeScreenshot(uuid: uuid)
            } catch {
                if let window = window { NSAlert(error: error).beginSheetModal(for: window) }
                return
            }
        }
        screenshots.remove(at: currentItem)
        updateCarousel(goto: currentItem - 1, animated: true)
    }

    @IBAction func finderAction(_ sender: NSButton!) {
        
        if let url = myDocument.rvm?.screenshotUrl {

            NSWorkspace.shared.open(url)
        }
    }
    
    @IBAction override func cancelAction(_ sender: Any!) {
                                
        hide()
                
        carousel.isHidden = true
        actionButton.isHidden = true
        text1.stringValue = ""
        text2.stringValue = ""
        
        screenshots = []
    }
}

//
// iCarousel data source and delegate
//

extension ScreenshotViewer: @preconcurrency iCarouselDataSource, @preconcurrency iCarouselDelegate {

    func numberOfItems(in carousel: iCarousel) -> Int {
                
        return screenshots.count
    }
    
    func carousel(_ carousel: iCarousel, viewForItemAt index: Int, reusing view: NSView?) -> NSView {
        
        let h = carousel.frame.height - 10
        let w = h * 4 / 3
        let itemView = NSImageView(frame: CGRect(x: 0, y: 0, width: w, height: h))
        
        if index < screenshots.count {
            itemView.image = screenshots[index].screen?.roundCorners()
        }
        return itemView
    }
    
    func carouselCurrentItemIndexDidChange(_ carousel: iCarousel) {
        
        updateLabels()
    }
}
