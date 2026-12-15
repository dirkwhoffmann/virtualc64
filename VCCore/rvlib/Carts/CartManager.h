// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Carts/CartTypes.h"
#include <functional>
#include <map>
#include <optional>
#include <shared_mutex>
#include <span>
#include <string_view>
#include <vector>

namespace retro::vault {

/* Identifies cartridges and keeps track of the ones found on disk
 *
 * Cartridges are media, not system Roms, which is why they are not handled by
 * the RomManager. So far, the Atari 2600 is the only supported machine. The
 * cartridges of the other machines come in files that describe themselves.
 *
 * Cartridges are identified by SHA-1. The database lists the original releases,
 * including their title, TV standard, and controller. Cartridges it doesn't
 * list are still usable: The manager detects the type from the image and takes
 * the title from the file name.
 *
 * To find cartridges on disk, call addFolder() and scanFolders(). After that,
 * getCart() leads from a checksum to the file, and getCarts() lists everything
 * that has been found.
 *
 * The shared instance is used from several threads (GUI and emulator), so all
 * accesses are synchronized. The database never changes and needs no lock.
 */
class CartManager {

    // Folders searched for cartridges
    std::vector<fs::path> folders;

    // Cartridges found by the most recent scan, sorted by checksum
    std::map<string, CartInfo, std::less<>> carts;

    // Guards the folder list and the scan results
    mutable std::shared_mutex mutex;

public:

    // Provides access to the shared instance
    static CartManager &shared();


    //
    // Querying the database
    //

    // Returns all known cartridges, sorted by checksum
    static std::span<const CartTraits> database();

    // Looks up a cartridge by checksum (40 lowercase hex digits)
    static std::optional<CartTraits> resolve(std::string_view sha1);


    //
    // Identifying cartridges
    //

    /* Gathers all available information about an image. If a path is given, the
     * file name is used to fill the gaps for cartridges that aren't listed. The
     * file itself is not accessed. Returns nothing if the image is empty.
     */
    static std::optional<CartInfo> identify(std::span<const u8> image, const fs::path &path = {});

    // Reads a file and identifies it. Returns nothing if it can't be read
    static std::optional<CartInfo> identify(const fs::path &path);


    //
    // Locating cartridges
    //

    // Returns a cartridge found by the most recent scan
    std::optional<CartInfo> getCart(std::string_view sha1) const;

    /* Returns all cartridges found by the most recent scan, sorted by title. If
     * a filter is given, only the cartridges it accepts are returned.
     */
    std::vector<CartInfo> getCarts(const std::function<bool(const CartInfo &)> &filter = {}) const;


    //
    // Managing the folder list
    //

    // Returns the folder list
    std::vector<fs::path> getFolderList() const;

    // Empties the folder list (does not discard scan results)
    void clearFolderList();

    // Appends a folder, ignoring duplicates
    void addFolder(const fs::path &path);

    /* Searches all folders, including their subfolders, and replaces the
     * results of the previous scan. Anything that can't be read is skipped. If
     * a cartridge exists more than once, the first file wins, so the folder
     * list doubles as a precedence order. Returns the number of cartridges.
     *
     * Files named ".a26" or after a cartridge type (".f8") are always added.
     * All kinds of files are named ".bin", so these are only added if the
     * cartridge is listed or if the file looks like one (see isPlausible).
     */
    isize scanFolders();

    // Discards the scan results
    void clearScanResults();

private:

    /* Checks if an image can be a cartridge. The last bank ends with the reset
     * vector, which has to point into the cartridge.
     */
    static bool isPlausible(const CartInfo &info, std::span<const u8> image);
};

}
