// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "Carts/CartManager.h"
#include "Carts/CartDetector.h"
#include "utl/abilities/Hashable.h"
#include "utl/storage/Buffer.h"
#include "utl/support/Strings.h"
#include <algorithm>
#include <mutex>

namespace retro::vault {

CartManager &
CartManager::shared()
{
    static CartManager instance;
    return instance;
}


//
// Querying the database
//

std::optional<CartTraits>
CartManager::resolve(std::string_view sha1)
{
    const auto db = database();

    auto it = std::lower_bound(db.begin(), db.end(), sha1, [](const CartTraits &t, std::string_view s) {
        return std::string_view(t.sha1) < s;
    });

    if (it != db.end() && std::string_view(it->sha1) == sha1) return *it;
    return std::nullopt;
}


//
// Identifying cartridges
//

std::optional<CartInfo>
CartManager::identify(std::span<const u8> image, const fs::path &path)
{
    if (image.empty()) return std::nullopt;

    CartInfo info;
    info.sha1 = utl::Hashable::sha1str(image.data(), isize(image.size()));
    info.path = path;
    info.size = isize(image.size());

    if (auto traits = resolve(info.sha1)) {

        info.listed     = true;
        info.name       = traits->name;
        info.title      = traits->title;
        info.vendor     = traits->vendor;
        info.year       = traits->year;
        info.type       = traits->type;
        info.video      = traits->video;
        info.controller = traits->controller;

    } else {

        // Take what the file name has to offer, e.g., "Foo (1982) (PAL).a26"
        info.name  = path.stem().string();
        info.title = info.name.substr(0, info.name.find_first_of("(["));
        while (info.title.ends_with(' ')) info.title.pop_back();

        const auto upper = utl::uppercased(info.name);
        if (upper.find("(PAL") != string::npos)        info.video = CartVideo::PAL;
        else if (upper.find("(NTSC") != string::npos)  info.video = CartVideo::NTSC;
        else if (upper.find("(SECAM") != string::npos) info.video = CartVideo::SECAM;

        info.type = CartDetector::typeOf(path);
    }

    if (info.type == CartType::UNKNOWN) info.type = CartDetector(image).detect();

    return info;
}

std::optional<CartInfo>
CartManager::identify(const fs::path &path)
{
    try {

        utl::Buffer<u8> buffer(path);
        return identify({ buffer.ptr, usize(buffer.size) }, path);

    } catch (...) {

        // Unreadable files are simply not cartridges as far as this class cares
        return std::nullopt;
    }
}

bool
CartManager::isPlausible(const CartInfo &info, std::span<const u8> image)
{
    if (info.type == CartType::UNKNOWN) return false;

    // These images have a size of their own and don't end with a Rom bank
    if (info.type == CartType::A26_AR || info.type == CartType::A26_DPC) return true;

    if (image.size() < 2048 || image.size() % 1024) return false;

    // These cartridges start in the first bank. FA2 images can have a 1 KB header
    if (info.type == CartType::A26_3EP) return image[0x3FD] & 0x10;
    if (info.type == CartType::A26_FA2) return image[(image.size() > 28 * 1024 ? 0x400 : 0) + 0xFFD] & 0x10;

    // The processor sees the cartridge at all addresses with bit 12 set
    return image[image.size() - 3] & 0x10;
}


//
// Locating cartridges
//

std::optional<CartInfo>
CartManager::getCart(std::string_view sha1) const
{
    std::shared_lock lock(mutex);

    if (auto it = carts.find(sha1); it != carts.end()) return it->second;
    return std::nullopt;
}

std::vector<CartInfo>
CartManager::getCarts(const std::function<bool(const CartInfo &)> &filter) const
{
    std::vector<CartInfo> result;

    {   std::shared_lock lock(mutex);

        for (const auto &[sha1, info] : carts) {
            if (!filter || filter(info)) result.push_back(info);
        }
    }

    // Compare the full name, too, to get the variants of a game in order
    std::stable_sort(result.begin(), result.end(), [](const CartInfo &a, const CartInfo &b) {

        const auto t1 = utl::lowercased(a.title), t2 = utl::lowercased(b.title);
        return t1 != t2 ? t1 < t2 : a.name < b.name;
    });

    return result;
}


//
// Managing the folder list
//

std::vector<fs::path>
CartManager::getFolderList() const
{
    std::shared_lock lock(mutex);
    return folders;
}

void
CartManager::clearFolderList()
{
    std::unique_lock lock(mutex);
    folders.clear();
}

void
CartManager::addFolder(const fs::path &path)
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
CartManager::clearScanResults()
{
    std::unique_lock lock(mutex);
    carts.clear();
}

isize
CartManager::scanFolders()
{
    // No cartridge is larger than that
    constexpr auto maxCartSize = 1024 * 1024;

    /* The scan works on copies, so lookups keep working (on the previous
     * results) while the folders are walked.
     */
    const auto folderList = getFolderList();
    decltype(carts) found;

    for (const auto &folder : folderList) {

        std::error_code ec;
        auto opts = fs::directory_options::skip_permission_denied;
        fs::recursive_directory_iterator it(folder, opts, ec), end;

        // A folder that has gone away is skipped, not an error
        for (; !ec && it != end; it.increment(ec)) {

            // Use a separate code, so a bad file doesn't end the walk
            std::error_code fec;

            const auto &path = it->path();
            const auto ext = utl::lowercased(path.extension().string());
            const auto bin = ext == ".bin";

            if (!bin && ext != ".a26" && CartDetector::typeOf(path) == CartType::UNKNOWN) continue;
            if (!it->is_regular_file(fec) || fec) continue;

            const auto size = it->file_size(fec);
            if (fec || size == 0 || size > maxCartSize) continue;

            try {

                utl::Buffer<u8> buffer(path);
                const std::span<const u8> image(buffer.ptr, usize(buffer.size));

                auto info = identify(image, path);
                if (!info) continue;
                if (bin && !info->listed && !isPlausible(*info, image)) continue;

                // Keeps the entry already present
                found.emplace(info->sha1, std::move(*info));

            } catch (...) { continue; }
        }
    }

    const auto count = isize(found.size());

    std::unique_lock lock(mutex);
    carts = std::move(found);

    return count;
}

}
