// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "Roms/RomManager.h"
#include "rvbase.h"
#include "utl/abilities/Hashable.h"
#include "utl/storage/Buffer.h"
#include <algorithm>

namespace retro::vault {


string
RomDateToString(RomDate date)
{
    static const char *names[] = {
        "", "January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"
    };

    if (date.year == 0) return "";
    if (date.month == 0 || date.month > 12) return std::to_string(date.year);

    return string(names[date.month]) + " " + std::to_string(date.year);
}

RomManager::RomManager()
{
    registerC64Roms();
    registerAmigaRoms();

    /* Index the database by both checksums. An entry carries exactly one of
     * them -- the other is zero -- so skipping zero keys keeps the two indices
     * disjoint. Without that guard, looking up an empty Rom slot (checksum 0)
     * would match the entries of the other machine.
     */
    for (const auto &traits : database) {

        if (traits.crc) crc32Info[traits.crc] = traits;
        if (traits.fnv) fnv64Info[traits.fnv] = traits;
    }
}

RomManager &
RomManager::shared()
{
    static RomManager instance;
    return instance;
}


const char *
RomManager::intern(const string &str) const
{
    std::lock_guard lock(stringMutex);
    return strings.insert(str).first->c_str();
}


//
// Querying the database
//

std::optional<RomTraits>
RomManager::resolveCRC32(u32 crc) const
{
    std::shared_lock lock(mutex);

    if (auto it = crc32Info.find(crc); it != crc32Info.end()) return it->second;
    return std::nullopt;
}

std::optional<RomTraits>
RomManager::resolveFNV64(u64 fnv) const
{
    std::shared_lock lock(mutex);

    if (auto it = fnv64Info.find(fnv); it != fnv64Info.end()) return it->second;
    return std::nullopt;
}

bool
RomManager::isKnownCRC32(u32 crc) const
{
    std::shared_lock lock(mutex);
    return crc32Info.contains(crc);
}

bool
RomManager::isKnownFNV64(u64 fnv) const
{
    std::shared_lock lock(mutex);
    return fnv64Info.contains(fnv);
}

std::vector<RomTraits>
RomManager::getRoms(const std::function<bool(const RomTraits &)> &filter) const
{
    std::shared_lock lock(mutex);
    std::vector<RomTraits> result;

    for (const auto &traits : database) {
        if (filter(traits)) result.push_back(traits);
    }

    return result;
}

std::optional<RomTraits>
RomManager::recognize(std::span<const u8> image, u32 crc, u64 fnv) const
{
    // The recognizers are set up in the constructor and never change
    for (const auto &recognizer : recognizers) {

        if (auto revision = recognizer.probe(image)) {

            auto traits = recognizer.traits;
            traits.crc = crc;
            traits.fnv = fnv;
            traits.revision = intern(*revision);
            return traits;
        }
    }

    return std::nullopt;
}

std::optional<RomTraits>
RomManager::identify(std::span<const u8> image) const
{
    if (image.empty()) return std::nullopt;

    auto crc = utl::Hashable::crc32(image.data(), isize(image.size()));
    auto fnv = utl::Hashable::fnv64(image.data(), isize(image.size()));

    {   std::shared_lock lock(mutex);

        // Look up the database, by either checksum
        std::optional<RomTraits> traits;
        if (auto it = crc32Info.find(crc); it != crc32Info.end()) traits = it->second;
        else if (auto it2 = fnv64Info.find(fnv); it2 != fnv64Info.end()) traits = it2->second;

        if (traits) {

            traits->crc = crc;
            traits->fnv = fnv;
            return traits;
        }
    }

    // Ask the recognizers
    return recognize(image, crc, fnv);
}

std::optional<RomTraits>
RomManager::resolve(const fs::path &path) const
{
    try {

        utl::Buffer<u8> buffer(path);
        return identify({ buffer.ptr, usize(buffer.size) });

    } catch (...) {

        // Unreadable files are simply not Roms as far as this class cares
        return std::nullopt;
    }
}

std::optional<RomTraits>
RomManager::learn(std::span<const u8> image, u32 crc, u64 fnv)
{
    // Checksum 0 is never a key (it stands for an empty Rom slot)
    if (crc == 0 || fnv == 0) return std::nullopt;

    std::unique_lock lock(mutex);

    // Look up the database, by either checksum
    std::optional<RomTraits> traits;
    if (auto it = crc32Info.find(crc); it != crc32Info.end()) traits = it->second;
    else if (auto it2 = fnv64Info.find(fnv); it2 != fnv64Info.end()) traits = it2->second;

    // Ask the recognizers, and add the Rom to the database if one knows it
    if (!traits && (traits = recognize(image, crc, fnv))) database.push_back(*traits);

    if (!traits) return std::nullopt;

    // Index the Rom under both checksums
    traits->crc = crc;
    traits->fnv = fnv;
    crc32Info[crc] = *traits;
    fnv64Info[fnv] = *traits;

    return traits;
}


//
// Locating real Rom files
//

std::optional<fs::path>
RomManager::getRom(const RomTraits &traits) const
{
    if (auto path = getRomCRC32(traits.crc)) return path;
    return getRomFNV64(traits.fnv);
}

std::optional<fs::path>
RomManager::getRomCRC32(u32 crc) const
{
    std::shared_lock lock(mutex);

    if (auto it = crc32Path.find(crc); it != crc32Path.end()) return it->second;
    return std::nullopt;
}

std::optional<fs::path>
RomManager::getRomFNV64(u64 fnv) const
{
    std::shared_lock lock(mutex);

    if (auto it = fnv64Path.find(fnv); it != fnv64Path.end()) return it->second;
    return std::nullopt;
}


//
// Managing the folder list
//

std::vector<fs::path>
RomManager::getFolderList() const
{
    std::shared_lock lock(mutex);
    return folders;
}

void
RomManager::clearFolderList()
{
    std::unique_lock lock(mutex);
    folders.clear();
}

void
RomManager::addFolder(const fs::path &path)
{
    /* Normalize first, so that the duplicate check is not defeated by a
     * trailing separator or a path spelled relative to the working directory.
     */
    std::error_code ec;
    auto folder = fs::weakly_canonical(path, ec);
    if (ec) folder = path;

    std::unique_lock lock(mutex);

    if (std::find(folders.begin(), folders.end(), folder) == folders.end()) {
        folders.push_back(folder);
    }
}

void
RomManager::clearScanResults()
{
    std::unique_lock lock(mutex);

    crc32Path.clear();
    fnv64Path.clear();
}

isize
RomManager::scanFolders(const std::function<bool(const fs::path &)> &filter)
{
    // Roms are small; anything larger is not worth hashing
    constexpr auto maxRomSize = 8 * 1024 * 1024;

    /* The scan works on copies, so lookups keep working (on the previous
     * results) while the folders are walked.
     */
    auto folderList = getFolderList();
    std::unordered_map<u32, fs::path> crcPaths;
    std::unordered_map<u64, fs::path> fnvPaths;

    for (const auto &folder : folderList) {

        std::error_code ec;
        auto opts = fs::directory_options::skip_permission_denied;
        fs::recursive_directory_iterator it(folder, opts, ec), end;

        // A folder that has gone away is skipped, not an error
        for (; !ec && it != end; it.increment(ec)) {

            /* Errors below use a separate code, so that a single unreadable
             * entry cannot be mistaken for a failure of the walk itself.
             */
            std::error_code fec;

            if (!it->is_regular_file(fec) || fec) continue;
            if (filter && !filter(it->path())) continue;

            auto size = it->file_size(fec);
            if (fec || size == 0 || size > maxRomSize) continue;

            try {

                utl::Buffer<u8> buffer(it->path());
                auto crc = buffer.crc32();
                auto fnv = buffer.fnv64();

                if (!learn({ buffer.ptr, usize(buffer.size) }, crc, fnv)) continue;

                /* emplace() keeps the entry already present, so the first file
                 * found for a checksum wins and the folder list acts as a
                 * precedence order.
                 */
                crcPaths.emplace(crc, it->path());
                fnvPaths.emplace(fnv, it->path());

            } catch (...) { continue; }
        }
    }

    // Each Rom located is listed under both checksums. Count it once.
    auto count = isize(crcPaths.size());

    std::unique_lock lock(mutex);
    crc32Path = std::move(crcPaths);
    fnv64Path = std::move(fnvPaths);

    return count;
}

}
