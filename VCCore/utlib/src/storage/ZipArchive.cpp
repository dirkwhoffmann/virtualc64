// -----------------------------------------------------------------------------
// This file is part of utlib - A lightweight utility library
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

// #include "utl/common.h"
#include "utl/storage/ZipArchive.h"
#include "utl/io/IOError.h"
#include "utl/storage/ZipError.h"
#include "zip.h"
#include <fstream>
#include <sstream>

namespace utl {

struct ZipEntry {

    zip_t *zip = nullptr;

    ZipEntry(zip_t *zip, const string &fileName) : zip(zip)
    {
        if (auto ec = zip_entry_open(zip, fileName.c_str()); ec)
            throw ZipError(ZipError::KUBA_ZIP_ERROR, ec);
    }

    ZipEntry(zip_t *zip, isize index) : zip(zip)
    {
        if (auto ec = zip_entry_openbyindex(zip, size_t(index)); ec)
            throw ZipError(ZipError::KUBA_ZIP_ERROR, ec);
    }

    ~ZipEntry()
    {
        if (zip) zip_entry_close(zip);
    }

    ZipEntry(const ZipEntry&) = delete;
    ZipEntry& operator=(const ZipEntry&) = delete;
    ZipEntry(ZipEntry&&) = delete;
    ZipEntry& operator=(ZipEntry&&) = delete;

};

ZipArchive::ZipArchive(const fs::path &path, char access) : path(path)
{
    if (access == 'r' && !fs::exists(path)) {
        throw IOError(IOError::FILE_NOT_FOUND, path);
    }

    switch (access) {

        case 'r': zip = zip_open(path.string().c_str(), 0, 'r'); break;
        case 'w': zip = zip_open(path.string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL, 'w'); break;
        case 'a': zip = zip_open(path.string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL, 'a'); break;
        default:  throw ZipError(ZipError::INVALID_ZIP_MODE, "'" + string(1, access) + "'");
    }

    if (zip == nullptr) {
        throw ZipError(ZipError::INVALID_ARCHIVE, path);
    }
}

ZipArchive::ZipArchive(ZipArchive &&other) noexcept
{
    path = other.path;
    zip = other.zip;
    sizeLimit = other.sizeLimit;
    other.path = fs::path {};
    other.zip = nullptr;
}

ZipArchive &
ZipArchive::operator=(ZipArchive &&other) noexcept
{
    if (this != &other) {

        ZipArchive temporary(std::move(other));
        this->swap(temporary);
    }
    return *this;
}

ZipArchive::~ZipArchive() noexcept
{
    close();
}

void
ZipArchive::close() noexcept
{
    if (zip) {

        zip_close(zip);
        zip = nullptr;
    }
}

void
ZipArchive::swap(ZipArchive &other) noexcept
{
    std::swap(path, other.path);
    std::swap(zip, other.zip);
    std::swap(sizeLimit, other.sizeLimit);
}

isize
ZipArchive::size() const
{
    return zip ? isize(zip_entries_total(zip)) : 0;
}

vector<string>
ZipArchive::listFiles() const
{
    assert(zip);
    vector<string> result;

    for (isize i = 0, n = size(); i < n; ++i) {

        ZipEntry open(zip, i);
        if (!zip_entry_isdir(zip)) result.emplace_back(zip_entry_name(zip));
    }

    return result;
}

bool
ZipArchive::isSafe(const string &name)
{
    // Archives created on Windows may contain backslashes
    auto isSlash = [](char c) { return c == '/' || c == '\\'; };

    // Reject absolute paths and drive letters
    if (name.empty() || isSlash(name[0]) || (name.size() > 1 && name[1] == ':')) return false;

    // Reject paths that lead to a parent folder
    for (usize start = 0; start <= name.size(); ) {

        auto end = start;
        while (end < name.size() && !isSlash(name[end])) end++;
        if (name.compare(start, end - start, "..") == 0) return false;
        start = end + 1;
    }

    return true;
}

bool
ZipArchive::isEncrypted() const
{
    // Bit 0 of the flags in the local file header tells if a password is needed
    std::ifstream stream(path, std::ios::binary);
    u8 header[8] = { };

    stream.seekg(std::streamoff(zip_entry_header_offset(zip)));
    stream.read((char *)header, sizeof(header));

    return stream && header[0] == 'P' && header[1] == 'K' && (header[6] & 1);
}

void
ZipArchive::checkEntry() const
{
    const string name = zip_entry_name(zip);

    if (zip_entry_isdir(zip)) throw ZipError(ZipError::NOT_A_FILE, name);
    if (isEncrypted()) throw ZipError(ZipError::ENCRYPTED, name);
    if (zip_entry_uncomp_size(zip) > (unsigned long long)sizeLimit) throw ZipError(ZipError::TOO_LARGE, name);
}

std::vector<u8>
ZipArchive::uncompress(const string &fileName)
{
    assert(zip);
    ZipEntry open(zip, fileName);
    checkEntry();

    void *buf = nullptr;
    size_t bufsize = 0;

    if (auto ec = zip_entry_read(zip, &buf, &bufsize); ec < 0) {

        free(buf);
        throw ZipError(ZipError::DAMAGED_ENTRY, fileName);
    }

    std::vector<u8> result((u8 *)buf, (u8 *)buf + bufsize);
    free(buf);
    return result;
}

void
ZipArchive::extractEntry(const fs::path &targetDir)
{
    const string name = zip_entry_name(zip);

    // Never write outside the target folder
    if (!isSafe(name)) throw ZipError(ZipError::UNSAFE_PATH, name);

    // Assemble target file name
    auto target = targetDir / fs::path(name);

    if (zip_entry_isdir(zip)) {

        fs::create_directories(target);
        return;
    }

    checkEntry();

    // Create all parent directories (if needed)
    fs::create_directories(target.parent_path());

    // Unzip file
    if (auto ec = zip_entry_fread(zip, target.string().c_str()); ec < 0) {

        // Don't leave an incomplete file behind
        std::error_code ignored;
        if (fs::is_regular_file(target, ignored)) fs::remove(target, ignored);

        if (ec == ZIP_ENOFILE) throw ZipError(ZipError::DAMAGED_ENTRY, name);
        throw ZipError(ZipError::KUBA_ZIP_ERROR, ec);
    }
}

void
ZipArchive::uncompress(const string &fileName, const fs::path &targetDir)
{
    assert(zip);

    if (!fs::is_directory(targetDir)) {
        throw ZipError(ZipError::NOT_A_DIRECTORY, targetDir);
    }

    ZipEntry open(zip, fileName);
    extractEntry(targetDir);
}

void
ZipArchive::uncompressAll(const fs::path &targetDir)
{
    assert(zip);

    if (!fs::is_directory(targetDir)) {
        throw ZipError(ZipError::NOT_A_DIRECTORY, targetDir);
    }

    // Check all items before writing the first one
    auto remaining = (unsigned long long)sizeLimit;

    for (isize i = 0, n = size(); i < n; ++i) {

        ZipEntry open(zip, i);
        const string name = zip_entry_name(zip);

        if (!isSafe(name)) throw ZipError(ZipError::UNSAFE_PATH, name);
        if (zip_entry_isdir(zip)) continue;

        checkEntry();
        if (zip_entry_uncomp_size(zip) > remaining) throw ZipError(ZipError::TOO_LARGE, path);
        remaining -= zip_entry_uncomp_size(zip);
    }

    for (isize i = 0, n = size(); i < n; ++i) {

        ZipEntry open(zip, i);
        extractEntry(targetDir);
    }
}

/*
void
ZipArchive::write(const fs::path &file)
{
    writeRelative( {file}, {} );
}

void
ZipArchive::write(const std::vector<fs::path> &files)
{
    writeRelative (files, {});
}
*/

void
ZipArchive::write(const fs::path &file, const fs::path &root)
{
    const std::vector<fs::path> files = { file };
    write(files, root);
}

void
ZipArchive::write(const std::vector<fs::path> &files, const fs::path &root)
{
    for (auto &item : files) {

        auto rel = fs::relative(item, root);

        if (rel.empty() || *rel.begin() == "..")
            throw IOError(IOError::FILE_NOT_FOUND, item);

        ZipEntry open(zip, rel.generic_string().c_str());

        if (auto ec = zip_entry_fwrite(zip, item.string().c_str()); ec < 0)
            throw ZipError(ZipError::KUBA_ZIP_ERROR, ec);
    }
}

void
ZipArchive::replace(const std::vector<fs::path> &files, const fs::path &root)
{
    auto temporaryPath = path;
    temporaryPath += ".tmp";

    try {

        // Create a new archive
        ZipArchive temporary(temporaryPath, 'w');
        temporary.write(files, root);
        temporary.close();

        // Make sure the new archive is readable before giving up the old one
        ZipArchive check(temporaryPath);
        check.close();

        // Replace the old archive with the new one on disk
        close();
        fs::rename(temporaryPath, path);

    } catch (...) {

        // Keep the old archive
        std::error_code ignored;
        fs::remove(temporaryPath, ignored);
        if (!zip) zip = zip_open(path.string().c_str(), 0, 'r');
        throw;
    }

    // Reopen the archive
    if (zip = zip_open(path.string().c_str(), 0, 'r'); zip == nullptr)
        throw ZipError(ZipError::INVALID_ARCHIVE, path);
}

}
