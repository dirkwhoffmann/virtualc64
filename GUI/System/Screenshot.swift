// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

class Screenshot: CustomStringConvertible {
    
    // The actual screenshot
    var screen: NSImage?
    
    // Proposed file format for this screenshot
    var format = NSBitmapImageRep.FileType.jpeg
    
    // Creation date
    var date = Date()

    // Image width and height
    var width: Int { return Int(screen?.size.width ?? 0) }
    var height: Int { return Int(screen?.size.height ?? 0) }

    // Indicates if the upscaled texture has been recorded
    var upscaled: Bool { return height > 1000 }

    // Textual description of the image source
    var sourceString: String {
        return upscaled ? "upscaled texture" : "emulator texture"
    }
    
    // Textual description of the image format
    var formatString: String {
        switch format {
        case .tiff: return "TIFF image"
        case .bmp:  return "BMP image"
        case .gif:  return "GIF image"
        case .jpeg: return "JPEG image"
        case .png:  return "PNG image"
        default:    return "Image"
        }
    }
    
    // Combined textual description
    var description: String {
        return formatString + " from " + sourceString
    }
    
    // Textual representation of the image size
    var sizeString: String {
        return screen != nil ? "\(width) x \(height)" : ""
    }
    
    // The file this screenshot was loaded from or saved to
    var url: URL?

    // The UUID of a screenshot stored in an RVM
    var uuid: String?

    init(screen: NSImage, format: NSBitmapImageRep.FileType) {
        
        self.screen = screen
        self.format = format
        date = Date()
    }
    
    convenience init?(fromUrl url: URL) {
        
        guard let format = url.imageFormat else { return nil }
        guard let image = NSImage(contentsOf: url) else { return nil }

        self.init(screen: image, format: format)
        self.url = url
    }

    convenience init?(from screenshot: RVMScreenshot) {

        self.init(fromUrl: screenshot.url)
        self.uuid = screenshot.uuid
        self.date = screenshot.date
    }

    // The encoded image and the matching file extension
    var data: Data? { screen?.representation(using: format) }
    var fileExtension: String {
        URL(fileURLWithPath: "x").byAddingExtension(for: format).pathExtension
    }

    func save(url: URL) throws {
        
        // Convert to target format
        guard let data = data else {
            throw AppError(what: "Failed to encode the screenshot.")
        }
        
        // Save to file
        try data.write(to: url, options: .atomic)
        self.url = url
    }
}
