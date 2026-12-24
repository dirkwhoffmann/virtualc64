// -----------------------------------------------------------------------------
// This file is part of swiftlib (Swift Helper Library)
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import UniformTypeIdentifiers

/* This file provides access to media files that are packed in zip archives or
 * collected in folders. It mirrors class MediaArchive of the Silicium apps.
 */

struct MediaError: LocalizedError {

    let errorDescription: String?
    init(_ description: String) { errorDescription = description }
}

/* A media file that is ready to be read. If the file has been unpacked from an
 * archive, it resides in a temporary folder, which is deleted together with
 * this object.
 */
final class MediaFile: Sendable {

    let url: URL

    // The file the user has chosen. This is the archive if the file has been unpacked.
    let origin: URL

    private let folder: URL?

    // Indicates that the file will vanish
    var isTemporary: Bool { folder != nil }

    // The location of all temporary folders of this process
    private static let root = FileManager.default.temporaryDirectory
        .appendingPathComponent("\(URL.appName)-Media-\(ProcessInfo.processInfo.processIdentifier)")

    // Refers to an existing file
    init(url: URL) { self.url = url; self.origin = url; self.folder = nil }

    // Refers to a file in a temporary folder
    init(url: URL, origin: URL, folder: URL) { self.url = url; self.origin = origin; self.folder = folder }

    deinit { if let folder = folder { try? FileManager.default.removeItem(at: folder) } }

    static func createFolder() throws -> URL {

        let folder = root.appendingPathComponent(UUID().uuidString)
        try FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true)
        return folder
    }

    // Removes all temporary files. To be called when the application terminates.
    static func cleanUp() { try? FileManager.default.removeItem(at: root) }
}

/* A ZIP archive or a folder with media files. Listing the files is quick, so it
 * can be done while an archive is dragged over a window: of an archive, only CUE
 * sheets are unpacked, and the number of files in a folder is limited.
 */
final class MediaArchive {

    struct Entry {

        // Position inside the archive
        let index: Int

        // Name of the file, including the folders inside the archive
        let path: String

        // Name of the file without folders
        var name: String { (path as NSString).lastPathComponent }

        // Lowercase suffix without the dot
        var suffix: String { (path as NSString).pathExtension.lowercased() }

        // Size in bytes (known for the files in a folder only)
        var size = 0

        /* Indicates that the file seems to be the image of a compact disc. Many
         * programs use BIN files. Only large ones can be discs.
         */
        var isDisc: Bool {
            suffix == "cue" || suffix == "iso" || (suffix == "bin" && size > 2 * 1024 * 1024)
        }
    }

    // The maximum number of items in a folder and the number of levels searched
    static let maxItems = 1000
    static let maxLevels = 5

    // Folders with these suffixes are documents
    private static let documentTypes = ["rvm", "vamiga", "vc64", "tiara"]

    let url: URL

    // The archive (nil if this is a folder)
    private var zip: ZipArchiveProxy?

    // All files except the hidden ones, sorted naturally
    private var files: [Entry] = []

    // The same without the files that belong to a CUE sheet
    private(set) var entries: [Entry] = []

    var isFolder: Bool { zip == nil }

    // Checks if a file is an archive (by looking at the name) or a folder
    static func isArchive(_ url: URL) -> Bool {

        var isDirectory: ObjCBool = false
        guard FileManager.default.fileExists(atPath: url.path, isDirectory: &isDirectory) else { return false }

        let suffix = url.pathExtension.lowercased()
        return isDirectory.boolValue ? !documentTypes.contains(suffix) : suffix == "zip"
    }

    // Opens an archive or a folder
    init(_ url: URL) throws {

        self.url = url
        if url.pathExtension.lowercased() == "zip" && !url.hasDirectoryPath { try readZip() } else { try readFolder() }

        // Sort naturally, so that "disk2" comes before "disk10"
        files.sort { $0.path.localizedStandardCompare($1.path) == .orderedAscending }

        // Leave out the files that belong to a CUE sheet. Errors are reported when the sheet is unpacked.
        var hidden = Set<Int>()
        for file in files where file.suffix == "cue" {
            for track in (try? tracks(of: file)) ?? [] { hidden.insert(track.index) }
        }
        entries = files.filter { !hidden.contains($0.index) }
    }

    private func readZip() throws {

        let exception = ExceptionWrapper()
        guard let zip = ZipArchiveProxy.open(with: url, exception: exception) else { throw MediaError(exception.what) }
        self.zip = zip

        for (index, path) in zip.files.enumerated() {

            // Skip hidden files and the resource forks added by macOS
            let parts = path.split(separator: "/")
            if parts.isEmpty || parts.contains(where: { $0.hasPrefix(".") || $0 == "__MACOSX" }) { continue }

            files.append(Entry(index: index, path: path))
        }
    }

    private func readFolder() throws {

        let keys: Set<URLResourceKey> = [.isDirectoryKey, .isRegularFileKey, .fileSizeKey]

        guard let enumerator = FileManager.default.enumerator(
            at: url, includingPropertiesForKeys: Array(keys), options: [.skipsHiddenFiles]) else {
            throw MediaError("The folder can't be read.")
        }

        // The user may have dropped a folder such as the home folder by mistake
        var count = 0
        while let item = enumerator.nextObject() as? URL {

            count += 1
            if count > MediaArchive.maxItems {
                throw MediaError("The folder contains too many files. Up to \(MediaArchive.maxItems) are supported.")
            }

            guard let values = try? item.resourceValues(forKeys: keys) else { continue }

            if values.isDirectory == true {

                let isDocument = MediaArchive.documentTypes.contains(item.pathExtension.lowercased())
                if isDocument || enumerator.level >= MediaArchive.maxLevels { enumerator.skipDescendants() }

            } else if values.isRegularFile == true {

                let path = item.pathComponents.suffix(enumerator.level).joined(separator: "/")
                files.append(Entry(index: files.count, path: path, size: values.fileSize ?? 0))
            }
        }
    }

    /* Returns the files that have one of the given suffixes. If 'cue' is among
     * them, only the images of compact discs are returned.
     */
    func entries(_ suffixes: [String]) -> [Entry] {

        let discs = suffixes.contains("cue")
        return entries.filter { suffixes.contains($0.suffix) && ($0.isDisc || !discs) }
    }

    /* Provides a file. The files a CUE sheet refers to are unpacked, too. Files
     * in a folder are used where they are.
     */
    func file(_ index: Int) throws -> MediaFile {

        guard let entry = files.first(where: { $0.index == index }) else {
            throw MediaError("\"\(url.lastPathComponent)\" has changed.")
        }
        guard let zip = zip else { return MediaFile(url: url.appendingPathComponent(entry.path)) }

        let folder = try MediaFile.createFolder()
        let result = MediaFile(url: folder.appendingPathComponent(entry.name), origin: url, folder: folder)

        // Use the same date each time, so that a disc is recognized if it is unpacked again (see RVMFile::importDisc)
        let date = url.modificationDate ?? Date()

        for item in (entry.suffix == "cue" ? try tracks(of: entry) : []) + [entry] {

            let target = folder.appendingPathComponent(item.name)
            let exception = ExceptionWrapper()
            if !zip.unpack(item.index, to: target, exception: exception) { throw MediaError(exception.what) }
            try FileManager.default.setAttributes([.modificationDate: date], ofItemAtPath: target.path)
        }
        return result
    }

    // Returns the files a CUE sheet in the archive refers to. Throws if one is missing.
    private func tracks(of sheet: Entry) throws -> [Entry] {

        // Sheets are small. Everything else is not a sheet.
        let maxSize = 256 * 1024
        var data = Data()

        if let zip = zip {

            let exception = ExceptionWrapper()
            guard let contents = zip.uncompress(sheet.index, limit: maxSize, exception: exception) else {
                throw MediaError(exception.what)
            }
            data = contents

        } else if sheet.size <= maxSize {

            data = try Data(contentsOf: url.appendingPathComponent(sheet.path))
        }

        // Ignore the case and the different ways to encode umlauts
        func key(_ path: String) -> String { path.precomposedStringWithCanonicalMapping.lowercased() }
        let folder = key(String(sheet.path.dropLast(sheet.name.count)))

        var result: [Entry] = []
        for file in MediaArchive.sheetFiles(data) {

            // Look for the file at the given location first, then next to the sheet (as CdImage::locate() does)
            let name = key(file.replacingOccurrences(of: "\\", with: "/"))
            guard let entry = files.first(where: { key($0.path) == folder + name }) ??
                    files.first(where: { key($0.path) == folder + (name as NSString).lastPathComponent }) else {
                throw MediaError("File \"\(file)\" not found.")
            }

            // A file may contain several tracks
            if !result.contains(where: { $0.index == entry.index }) { result.append(entry) }
        }
        return result
    }

    // Returns the names of the files a CUE sheet refers to
    static func sheetFiles(_ data: Data) -> [String] {

        let text = String(data: data, encoding: .utf8) ?? String(data: data, encoding: .isoLatin1) ?? ""
        var result: [String] = []

        for line in text.components(separatedBy: .newlines) {

            // Skip the byte order mark which some programs write
            let line = line.trimmingCharacters(in: .whitespaces.union(CharacterSet(charactersIn: "\u{FEFF}")))
            guard line.lowercased().hasPrefix("file"), line.dropFirst(4).first?.isWhitespace == true else { continue }

            // The name is enclosed in quotes if it contains spaces
            let name = line.dropFirst(4).drop { $0.isWhitespace }
            result.append(String(name.first == "\"" ? name.dropFirst().prefix { $0 != "\"" } : name.prefix { !$0.isWhitespace }))
        }
        return result
    }
}

//
// Opening media files
//

extension MediaArchive {

    /* Provides the medium the user has dropped or selected. Files other than
     * archives and folders are passed on as they are. If there are several files
     * with one of the given suffixes, the user is asked which one to use. Files
     * are unpacked in the background. A box is shown if this takes a while.
     */
    @MainActor
    static func open(_ url: URL, suffixes: [String], window: NSWindow?,
                     proceed: @escaping @MainActor (MediaFile) throws -> Void,
                     failure: @escaping @MainActor (Error) -> Void) {

        func finish(_ file: MediaFile) { do { try proceed(file) } catch { failure(error) } }

        if !isArchive(url) { finish(MediaFile(url: url)); return }

        do {

            let archive = try MediaArchive(url)
            let entries = archive.entries(suffixes)
            let isFolder = archive.isFolder

            func use(_ entry: Entry) {

                // Files in a folder don't have to be unpacked
                if isFolder {
                    do { finish(try archive.file(entry.index)) } catch { failure(error) }
                } else {
                    unpack(url, index: entry.index, window: window, proceed: finish, failure: failure)
                }
            }

            if entries.isEmpty {
                throw MediaError("The \(isFolder ? "folder" : "archive") contains no suitable files (\(suffixes.joined(separator: ", "))).")
            }
            if entries.count == 1 { use(entries[0]); return }

            choose(from: entries, name: url.lastPathComponent, window: window, proceed: use)

        } catch { failure(error) }
    }

    // Asks the user for one of several files
    @MainActor
    private static func choose(from entries: [Entry], name: String, window: NSWindow?,
                               proceed: @escaping @MainActor (Entry) -> Void) {

        // Show the folders if the names alone are ambiguous
        let unique = Set(entries.map { $0.name }).count == entries.count

        let popup = NSPopUpButton(frame: NSRect(x: 0, y: 0, width: 320, height: 26))
        for entry in entries {
            popup.menu?.addItem(NSMenuItem(title: unique ? entry.name : entry.path, action: nil, keyEquivalent: ""))
        }
        popup.selectItem(at: 0)
        popup.cell?.lineBreakMode = .byTruncatingMiddle

        let alert = NSAlert()
        alert.messageText = "Choose a File"
        alert.informativeText = "\"\(name)\" contains several files. Which one do you want to use?"
        alert.accessoryView = popup
        alert.addButton(withTitle: "OK")
        alert.addButton(withTitle: "Cancel")

        func handle(_ response: NSApplication.ModalResponse) {

            if response != .alertFirstButtonReturn { return }

            // Let the sheet disappear first, as the next step may show another one
            let entry = entries[popup.indexOfSelectedItem]
            DispatchQueue.main.async { proceed(entry) }
        }

        if let window = window {
            alert.beginSheetModal(for: window) { handle($0) }
        } else {
            handle(alert.runModal())
        }
    }

    @MainActor
    private static func unpack(_ url: URL, index: Int, window: NSWindow?,
                               proceed: @escaping @MainActor (MediaFile) -> Void,
                               failure: @escaping @MainActor (Error) -> Void) {

        // Don't bother the user if the job is done in a moment
        let busy = MediaBusyBox("Unpacking...", window: window)

        Task { @MainActor in

            let result = await Task.detached(priority: .userInitiated) {
                Result { try MediaArchive(url).file(index) }
            }.value

            busy.close()

            switch result {
            case .success(let file): proceed(file)
            case .failure(let error): failure(error)
            }
        }
    }
}

// A box with a spinning wheel, attached to a window as a sheet if a job takes a while
@MainActor
class MediaBusyBox {

    private let panel = NSPanel(contentRect: NSRect(x: 0, y: 0, width: 220, height: 100),
                                styleMask: [.titled], backing: .buffered, defer: true)
    private let text: String
    private weak var window: NSWindow?
    private var closed = false

    init(_ text: String, window: NSWindow?, delay: Double = 0.3) {

        self.text = text
        self.window = window
        DispatchQueue.main.asyncAfter(deadline: .now() + delay) { self.open() }
    }

    private func open() {

        guard let window = window, window.attachedSheet == nil, !closed else { return }

        let indicator = NSProgressIndicator()
        indicator.style = .spinning
        indicator.startAnimation(nil)

        let stack = NSStackView(views: [indicator, NSTextField(labelWithString: text)])
        stack.orientation = .vertical
        stack.spacing = 12
        stack.edgeInsets = NSEdgeInsets(top: 16, left: 16, bottom: 16, right: 16)
        panel.contentView = stack

        window.beginSheet(panel)
    }

    func close() {

        closed = true
        panel.sheetParent?.endSheet(panel)
    }
}
