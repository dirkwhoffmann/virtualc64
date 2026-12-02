// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import UniformTypeIdentifiers

class MyDocumentController: NSDocumentController {

    // The files a document has been made from (successfully or not)
    private(set) var requestedURLs: Set<URL> = []

    override func makeDocument(withContentsOf url: URL,
                               ofType typeName: String) throws -> NSDocument {

        var doc : NSDocument!

        requestedURLs.insert(url.standardizedFileURL)

        loginfo(.lifetime, "makeDocument(withContentsOf: \(url), ofType: \(typeName)")

        if typeName != UTType.capsule.identifier {

            // For media files and workspaces, attach the file to a new untitled document
            doc = try super.makeUntitledDocument(ofType: UTType.capsule.identifier)

        } else {

            // For capsules, follow the standard procedure
            doc = try super.makeDocument(withContentsOf: url, ofType: typeName)
        }

        (doc as? MyDocument)?.launchURL = url
        return doc
    }
}
