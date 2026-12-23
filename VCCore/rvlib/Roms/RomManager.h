// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Roms/RomTypes.h"
#include "rvbase.h"
#include <functional>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace retro::vault {

/* Recognizes a family of Roms by content
 *
 * Some Roms are rebuilt so often (e.g., KickSlopStart, several times a week)
 * that listing every build by checksum is hopeless. A recognizer inspects the
 * Rom image instead and reads the revision from it.
 */
struct RomRecognizer {

    // Describes the family (checksums and revision are filled in per Rom)
    RomTraits traits;

    // Returns the revision if the image belongs to the family
    std::function<std::optional<string>(std::span<const u8>)> probe;
};

/* The Rom database. Knows every Rom RetroVault can put a name to, across all
 * machines -- the C64 and Amiga tables used to live in a RomDatabase.h of their
 * own inside VCCore and VACore respectively.
 *
 * Roms are identified by hash, and which hash depends on the machine: the
 * database lists C64 Roms by FNV-1a and Amiga Roms by CRC32, leaving the other
 * at zero. The cores, however, also locate Roms by CRC32 on both machines
 * (e.g., roms/<crc>.rom in a workspace). Hence, whenever a Rom file is seen in
 * a folder scan, its entry learns the missing checksum and is indexed under
 * both. The lookups are named rather than overloaded on the key type, because
 * the key types alone don't tell the two apart.
 *
 * Roms the database does not list by checksum can still be known by content.
 * The recognizers identify them (see RomRecognizer), and a folder scan adds
 * each one it finds to the database.
 *
 * Knowing *of* a Rom is separate from having it: the database says what a
 * checksum means, and a scan of the folder list says where the matching file
 * lives on disk. Call addFolder() and scanFolders() to establish the latter,
 * then getRom() to go from a database entry to a real file.
 *
 * The shared instance is used from several threads (GUI and emulator), so all
 * accesses are synchronized.
 */
class RomManager {

    // The Rom database, in registration order
    std::vector<RomTraits> database;

    // The same database, indexed by both checksums
    std::unordered_map<u32, RomTraits> crc32Info;
    std::unordered_map<u64, RomTraits> fnv64Info;

    // Folders searched for real Rom files
    std::vector<fs::path> folders;

    // Result of the most recent folder scan
    std::unordered_map<u32, fs::path> crc32Path;
    std::unordered_map<u64, fs::path> fnv64Path;

    // Recognizers for Roms the database does not list, in registration order
    std::vector<RomRecognizer> recognizers;

    /* Revisions read from Rom images. RomTraits refer to them by pointer, so
     * they are never removed. Elements of an unordered_set keep their address
     * when the set grows.
     */
    mutable std::unordered_set<string> strings;

    // Guards the database, the indices, the folder list, and the scan results
    mutable std::shared_mutex mutex;

    // Guards the strings
    mutable std::mutex stringMutex;

    // Appends the known Roms to 'database' and 'recognizers' -- implemented in
    // RomsC64.cpp and RomsAmiga.cpp respectively, to keep this class out of the
    // huge literal tables
    void registerC64Roms();
    void registerAmigaRoms();

    // Returns a copy of a string that lives as long as this object
    const char *intern(const string &str) const;

    // Asks the recognizers about a Rom image
    std::optional<RomTraits> recognize(std::span<const u8> image, u32 crc, u64 fnv) const;

    /* Identifies a Rom image found in a folder scan and indexes it under both
     * checksums. Adds the Roms the recognizers identify to the database.
     */
    std::optional<RomTraits> learn(std::span<const u8> image, u32 crc, u64 fnv);

public:

    RomManager();

    /* Provides access to the shared instance. The cores reach the database
     * from static context, and the folder list is a per-application setting,
     * so both work off this one.
     */
    static RomManager &shared();


    //
    // Querying the database
    //

    // Looks up a Rom by checksum
    std::optional<RomTraits> resolveCRC32(u32 crc) const;
    std::optional<RomTraits> resolveFNV64(u64 fnv) const;

    /* Looks up a Rom by image. Both checksums are computed, and the
     * recognizers are asked if the database does not list the Rom, so this
     * identifies a Rom the folder scan never saw. The result carries both
     * checksums. Returns nothing if the image matches nothing.
     */
    std::optional<RomTraits> identify(std::span<const u8> image) const;

    // Looks up a Rom by file (see identify)
    std::optional<RomTraits> resolve(const fs::path &path) const;

    // Returns every database entry the filter accepts, e.g.:
    // getRoms([](const RomTraits &t) { return t.vendor == RomVendor::AROS; })
    std::vector<RomTraits> getRoms(const std::function<bool(const RomTraits &)> &filter) const;

    // Indicates whether a checksum belongs to a known Rom
    bool isKnownCRC32(u32 crc) const;
    bool isKnownFNV64(u64 fnv) const;

    /* Returns the CRC32 checksums of the Roms an Amiga model shipped with, in
     * order of preference. Models are named as vAmiga's model presets are
     * (A500, A1000, A2000, A500P, A600, A1200, A3000, A4000, CD32). Returns an empty
     * list for any other name.
     */
    static std::vector<u32> shippedAmigaRoms(std::string_view model);


    //
    // Locating real Rom files
    //

    /* Returns the file holding this Rom, as found by the most recent scan.
     * Returns nothing if no scan has run, or if no scanned folder holds it.
     */
    std::optional<fs::path> getRom(const RomTraits &traits) const;
    std::optional<fs::path> getRomCRC32(u32 crc) const;
    std::optional<fs::path> getRomFNV64(u64 fnv) const;


    //
    // Managing the folder list
    //

    // Returns the folder list
    std::vector<fs::path> getFolderList() const;

    // Empties the folder list (does not discard scan results)
    void clearFolderList();

    // Appends a folder, ignoring duplicates
    void addFolder(const fs::path &path);

    /* Rescans all folders and rebuilds the checksum-to-path maps. Recurses into
     * subdirectories, and skips anything it cannot read rather than failing the
     * whole scan. Earlier folders win: the first file found for a checksum is
     * the one kept, so the folder list doubles as a precedence order. Returns
     * the number of Roms located. If a filter is given, files it rejects are
     * skipped without being read.
     *
     * Every Rom found is indexed under both checksums, and Roms identified by
     * a recognizer are added to the database (see learn).
     */
    isize scanFolders(const std::function<bool(const fs::path &)> &filter = {});

    // Discards the scan results
    void clearScanResults();
};

}
