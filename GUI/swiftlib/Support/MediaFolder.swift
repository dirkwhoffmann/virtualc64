// -----------------------------------------------------------------------------
// This file is part of swiftlib (Swift Helper Library)
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

/* The media folder of a virtual machine (see RVMFile::mediaDir). It holds the
 * media that belong to the machine, whether they are inserted or not. The user
 * may change the folder in Finder at any time, so it is read whenever a menu
 * opens. The class mirrors class MediaFolder of the Silicium apps.
 */
struct MediaFolder {

    let url: URL

    //
    // Listing files
    //

    // Returns all files with one of the given suffixes, sorted naturally
    func files(_ suffixes: [String]) -> [URL] {

        return sorted(contents(of: url).filter { suffixes.contains($0.pathExtension.lowercased()) && !$0.hasDirectoryPath })
    }

    /* Returns the images of all compact discs. Every disc has a folder of its
     * own, because it may consist of several files (see RVMFile::importDisc).
     * The user may have added images without a folder, too.
     */
    func discs() -> [URL] {

        func find(_ items: [URL]) -> [URL] {

            // Only the CUE sheet counts if there is one
            let files = items.filter { !$0.hasDirectoryPath }
            let sheets = files.filter { $0.pathExtension.lowercased() == "cue" }
            return sheets.isEmpty ? files.filter { ["iso", "bin"].contains($0.pathExtension.lowercased()) } : sheets
        }

        let items = contents(of: url)
        return sorted(find(items) + items.filter { $0.hasDirectoryPath }.flatMap { find(contents(of: $0)) })
    }

    private func contents(of folder: URL) -> [URL] {

        return (try? FileManager.default.contentsOfDirectory(
            at: folder, includingPropertiesForKeys: [.isDirectoryKey], options: [.skipsHiddenFiles])) ?? []
    }

    private func sorted(_ urls: [URL]) -> [URL] {

        return urls.sorted {
            $0.lastPathComponent.localizedStandardCompare($1.lastPathComponent) == .orderedAscending
        }
    }

    //
    // Adding files
    //

    // Creates the folder if it doesn't exist
    func create() throws {

        try FileManager.default.createDirectory(at: url, withIntermediateDirectories: true)
    }

    /* Copies a file into the folder. If the file is an archive, all suitable
     * files inside are added. Files the folder already contains are skipped.
     */
    func add(_ file: URL, suffixes: [String]) throws {

        if MediaArchive.isArchive(file) {

            let archive = try MediaArchive(file)
            let entries = archive.entries(suffixes)
            if entries.isEmpty { throw MediaError("The archive contains no suitable files.") }

            try create()
            for entry in entries {

                // An unpacked file vanishes together with its object
                let unpacked = try archive.file(entry.index)
                try withExtendedLifetime(unpacked) { try copy(unpacked.url) }
            }

        } else {

            // Other files would not show up in the list
            if !suffixes.contains(file.pathExtension.lowercased()) {
                throw MediaError("The type of file \"\(file.lastPathComponent)\" is not supported.")
            }

            try create()
            try copy(file)
        }
    }

    private func copy(_ file: URL) throws {

        let stem = file.deletingPathExtension().lastPathComponent
        var nr = 1

        // If the name is taken by a file with other contents, add a number
        while true {

            let target = url.appendingPathComponent(stem + (nr > 1 ? "\(nr)" : "")).appendingPathExtension(file.pathExtension)

            if !FileManager.default.fileExists(atPath: target.path) {
                try FileManager.default.copyItem(at: file, to: target)
                return
            }
            if FileManager.default.contentsEqual(atPath: file.path, andPath: target.path) { return }
            nr += 1
        }
    }
}

//
// Menus
//

extension NSMenu {

    /* Fills a menu with the media of a virtual machine. The URLs are stored as
     * represented objects. All actions are sent to the first responder.
     */
    func fill(media files: [URL], tag: Int, image: NSImage?, insert: Selector, add: Selector, browse: Selector) {

        // Don't touch the menu if nothing has changed
        if !items.isEmpty && items.compactMap({ $0.representedObject as? URL }) == files { return }

        func append(_ title: String, _ action: Selector, _ url: URL? = nil) {

            let item = NSMenuItem(title: title, action: action, keyEquivalent: "")
            item.tag = tag
            item.representedObject = url
            item.image = url == nil ? nil : image
            addItem(item)
        }

        removeAllItems()
        for file in files { append(file.lastPathComponent, insert, file) }
        if !files.isEmpty { addItem(.separator()) }
        append("Add...", add)
        append("Show in Finder", browse)
    }
}
