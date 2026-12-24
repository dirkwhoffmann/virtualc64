// -----------------------------------------------------------------------------
// This file is part of utlib - A lightweight utility library
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "utl/storage/Buffer.h"
#include <regex>

struct zip_t;

namespace utl {

class ZipArchive {

    // Path to the Zip archive
    fs::path path;

    // KubaZip handle
    zip_t *zip = nullptr;

public:

    /* The largest amount of data a single call uncompresses, in bytes. It
     * protects against small archives that expand to gigantic files.
     */
    isize sizeLimit = 1024 * 1024 * 1024;

    ZipArchive(const fs::path &path, char access = 'r');
    ZipArchive(ZipArchive &&other) noexcept;
    ZipArchive &operator=(ZipArchive &&other) noexcept;
    ZipArchive(const ZipArchive &) = delete;
    ZipArchive &operator=(const ZipArchive &) = delete;
    ~ZipArchive() noexcept;

    void close() noexcept;
    void swap(ZipArchive &other) noexcept;

    // Returns the number of items in the archive, including folders
    isize size() const;

    // Returns a list of all files in the archive, without folders
    vector<string> listFiles() const;

    // Extracts a file from the archive
    std::vector<u8> uncompress(const string &fileName);

    /* Reads files from the archive. Nothing is written outside the target
     * folder. If an item would end up there, UNSAFE_PATH is thrown.
     */
    void uncompress(const string &fileName, const fs::path &targetDir);
    void uncompressAll(const fs::path &targetDir);

    // Write files into the archive with absolute paths
    // void write(const fs::path &file);
    // void write(const std::vector<fs::path> &files);

    // Write files into the archive with relative paths to root
    void write(const fs::path &file, const fs::path &root);
    void write(const std::vector<fs::path> &files, const fs::path &root);

    // Replaced the archive with the provided files
    void replace(const std::vector<fs::path> &files, const fs::path &root);

private:

    // Checks if an item stays inside the folder it is uncompressed to
    static bool isSafe(const string &name);

    // Throws an exception if the opened item can't be uncompressed
    void checkEntry() const;

    // Checks if the opened item is protected by a password
    bool isEncrypted() const;

    // Writes the opened item into a folder
    void extractEntry(const fs::path &targetDir);
};

}
