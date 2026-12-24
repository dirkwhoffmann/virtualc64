// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "rvconfig.h"
#include "rvbase.h"
#include "RVMFile.h"
#include "Manifest.h"
#include "Images/ImageTypes.h"
#include "Images/ImageError.h"
#include "utl/chrono.h"
#include "utl/io.h"
#include "utl/support.h"
#include <chrono>
#include <ctime>
#include <format>
#include <fstream>
#include <algorithm>
#include <sstream>
#include <set>

#ifdef __APPLE__
#include <copyfile.h>
#endif

namespace retro::vault {

    namespace fs = std::filesystem;
    using utl::IOError;

    /* An RVM is identified by its suffix alone: a directory named
     * *.rvm. This never has to look inside and never has to stat.
     *
     * A directory carrying an extension is valid on every platform we build
     * for: it is the macOS bundle convention (.app, .rtfd), and Win32 forbids
     * only a *trailing* period, not an interior one.
     *
     * As with any other format here, this classifies without validating. A
     * '.rvm' holding no manifest is reported as an RVM and then fails
     * to open with VM_NO_MANIFEST, which says more than "unknown file type"
     * would.
     */
    optional<ImageInfo>
    RVMFile::about(const fs::path &path)
    {
        if (utl::lowercased(path.extension().string()) == suffix) {
            return {{ ImageType::VM, ImageFormat::RVM }};
        }

        return {};
    }

    std::vector<string>
    RVMFile::describeImage() const noexcept
    {
        return {
            manifest.name.empty() ? "Virtual Machine" : manifest.name,
            PlatformEnum::key(manifest.platform),
            std::format("{} Snapshot{}", manifest.numSnapshots(),
                        manifest.numSnapshots() != 1 ? "s" : "")
        };
    }

    u64
    RVMFile::hash(HashAlgorithm algorithm) const
    {
        const auto id = manifest.uuid.toString() + "@" + std::to_string(manifest.generation);
        return Hashable::hash((const u8 *)id.data(), isize(id.size()), algorithm);
    }

    RVMFile::RVMFile(CreateTag, const fs::path &path) {
        init(Create, path);
    }

    RVMFile::RVMFile(OpenTag, const fs::path &path) {
        init(Open, path);
    }

    RVMFile::RVMFile(CloneTag, const fs::path &path, const fs::path &clone) {
        init(Clone, path, clone);
    }

    void
    RVMFile::init(RVMFile::CreateTag, const fs::path &path) {

        // The suffix is what every later reader classifies this machine by,
        // so it is not the caller's to get wrong
        this->path = utl::ensureExtension(path, suffix);

        std::error_code ec;

        // If the item exists, delete it before proceeding
        utl::remove(this->path);

        // Create empty directory
        fs::create_directories(this->path, ec);
        if (ec) throw utl::IOError(utl::IOError::DIR_CANT_CREATE, this->path);

        /* Ask Finder to show the tree as a single file. The exported UTI in
         * the apps' Info.plists say the same thing, but only to Macs where
         * one of them is installed; the flag is carried by the folder itself and
         * survives the copy to a machine that has never seen it.
         */
        utl::setPackageBit(this->path);

        // Prepare the manifest
        manifest.created = std::time(nullptr);
        manifest.modified = manifest.created;

        // Save changes
        persist();
    }

    void
    RVMFile::init(RVMFile::OpenTag, const fs::path &path) {
        this->path = path;

        std::error_code ec;

        if (!fs::exists(path)) {
            throw ImageError(ImageError::VM_NOT_FOUND);
        }

        auto status = fs::status(path, ec);
        if (ec) throw ImageError(ImageError::VM_CANT_OPEN);

        const auto perms = status.permissions();

        const bool readable = (perms & fs::perms::owner_read) != fs::perms::none ||
                              (perms & fs::perms::group_read) != fs::perms::none ||
                              (perms & fs::perms::others_read) != fs::perms::none;

        if (!readable) {
            throw ImageError(ImageError::VM_CANT_OPEN);
        }

        /* An RVM is a directory, and only a directory.
         *
         * about() classifies by the suffix alone, so anything at all can
         * arrive here wearing a '.rvm'. The one case worth naming is a ZIP
         * archive: that was a supported backing until the format was reduced
         * to folders, and a machine left over from then is a file, not a
         * tree. Every path below assumes it can walk the root, so this is
         * caught once, here, rather than as a puzzling failure later.
         */
        if (!fs::is_directory(path, ec) || ec) {
            throw ImageError(ImageError::VM_CORRUPTED, "not a folder");
        }

        readManifest();
    }

    void
    RVMFile::init(CloneTag, const fs::path &path, const fs::path &clonePath) {
        // Open the source RVM
        RVMFile src(path);

        // Create this RVM. init(Create) settles the clone's suffix, so
        // getSourcePath() -- not clonePath -- is the name it ends up under.
        init(Create, clonePath);

        // Copy the source machine's tree into ours
        copyFolder(src.root(), root());

        // Update the manifest
        manifest.load(root() / Manifest::fileName);

        // Drop any metadata and make the clone writable
        manifest.meta.reset();
        manifest.readOnly = false;

        // Write changes back to the RVM
        persist();
    }

    void
    RVMFile::requireWritable() const
    {
        if (isReadOnly()) throw ImageError(ImageError::VM_READ_ONLY);
    }

    void
    RVMFile::persist()
    {
        // Only proceed if we have write permission
        requireWritable();

        // Make sure that a consistent machine is written
        tidyUp();

        // Assign UUIDs to new entries
        assignUUIDs();

        // Update the modification date and the generation counter
        manifest.modified = time(nullptr);
        manifest.generation++;

        /* Save the manifest. The rest of the tree is already where it
         * belongs -- callers write their assets straight into root() -- so
         * this is the whole of it.
         */
        manifest.save(root() / Manifest::fileName);
    }

    void
    RVMFile::readManifest()
    {
        const auto file = root() / Manifest::fileName;

        if (!fs::exists(file)) throw ImageError(ImageError::VM_NO_MANIFEST);
        manifest = Manifest(file);
        assignUUIDs();
    }

    void
    RVMFile::assignUUIDs()
    {
        manifest.uuid = deriveUUID();
        for (auto &info : manifest.snapshots.get()) info.uuid = snapshotUUID(info.binary);
        for (auto &info : manifest.screenshots) info.uuid = screenshotUUID(info.file);
    }

    utl::UUID
    RVMFile::snapshotUUID(const fs::path &binary) const
    {
        return deriveUUID(fs::path(snapshotDir) / binary);
    }

    utl::UUID
    RVMFile::screenshotUUID(const fs::path &file) const
    {
        return deriveUUID(fs::path(screenshotDir) / file);
    }

    utl::UUID
    RVMFile::deriveUUID(const fs::path &file) const
    {
        // The same RVM can be opened by different paths (e.g., symbolic links)
        std::error_code ec;
        auto base = fs::canonical(root(), ec);
        if (ec) base = fs::absolute(root(), ec).lexically_normal();

        const auto name = (file.empty() ? base : base / file).generic_u8string();
        const auto eman = std::u8string(name.rbegin(), name.rend());

        // Hash the name in both directions to get two independent halves
        utl::UUID uuid {
            Hashable::fnv64((const u8 *)name.data(), isize(name.size())),
            Hashable::fnv64((const u8 *)eman.data(), isize(eman.size()))
        };

        // Mark as version 8 (custom) with the standard variant
        uuid.high = (uuid.high & 0xFFFFFFFFFFFF0FFFULL) | 0x0000000000008000ULL;
        uuid.low  = (uuid.low  & 0x3FFFFFFFFFFFFFFFULL) | 0x8000000000000000ULL;

        return uuid;
    }

    bool
    RVMFile::isOutdated() const
    {
        try {
            return Manifest(root() / Manifest::fileName).generation > manifest.generation;
        } catch (const std::exception &) {
            return false;
        }
    }

    // File types the screenshots folder may contain
    static bool
    isScreenshotFile(const fs::path &path)
    {
        static const std::set<string> types = { ".png", ".jpg", ".jpeg", ".tif", ".tiff", ".gif", ".bmp" };
        return types.contains(utl::lowercased(path.extension().string()));
    }

    fs::path
    RVMFile::screenshotPath(const ScreenshotInfo &info) const
    {
        return root() / screenshotDir / info.file;
    }

    ScreenshotInfo
    RVMFile::addScreenshot(const u8 *data, isize size, const string &extension)
    {
        requireWritable();

        const auto folder = root() / screenshotDir;
        const auto now = std::time(nullptr);

        std::error_code ec;
        fs::create_directories(folder, ec);
        if (ec) throw utl::IOError(utl::IOError::DIR_CANT_CREATE, folder);

        // Name the file after the date (colons are not allowed in Finder)
        char date[32];
        const auto local = utl::Time::local(now);
        std::strftime(date, sizeof(date), "%Y-%m-%d %H.%M.%S", &local);

        const auto suffix = extension.empty() ? string("") : "." + extension;
        fs::path file = string(date) + suffix;
        for (isize nr = 2; fs::exists(folder / file, ec); nr++) {
            file = std::format("{} ({}){}", date, nr, suffix);
        }

        // Write the image
        {
            std::ofstream stream(folder / file, std::ios::binary);
            if (!stream.is_open()) throw utl::IOError(utl::IOError::FILE_CANT_WRITE, folder / file);
            stream.write((const char *)data, std::streamsize(size));
            if (!stream) throw utl::IOError(utl::IOError::FILE_CANT_WRITE, folder / file);
        }

        // List it in the manifest
        ScreenshotInfo info {
            .uuid = screenshotUUID(file),
            .name = "",
            .created = now,
            .modified = now,
            .file = file
        };
        // The new screenshot is the newest, also among those of the same second
        manifest.screenshots.insert(manifest.screenshots.begin(), info);
        persist();

        return info;
    }

    void
    RVMFile::removeScreenshot(utl::UUID uuid)
    {
        requireWritable();

        if (auto *info = manifest.lookupScreenshot(uuid)) {

            /* Delete the file first. A file without an entry would be listed
             * again by the next persist() (see tidyUp).
             */
            std::error_code ec;
            fs::remove(screenshotPath(*info), ec);
            if (ec) throw utl::IOError(utl::IOError::FILE_CANT_WRITE, screenshotPath(*info));

            manifest.removeScreenshot(uuid);
            persist();
        }
    }

    void
    RVMFile::copyScreenshots(const RVMFile &source)
    {
        requireWritable();

        const auto &list = source.getManifest().screenshots;
        if (list.empty()) return;

        const auto to = root() / screenshotDir;
        fs::create_directories(to);

        for (const auto &info : list) {

            fs::copy_file(source.screenshotPath(info), to / info.file, fs::copy_options::overwrite_existing);
            // Replace an entry describing the same file
            std::erase_if(manifest.screenshots, [&](const ScreenshotInfo &other) {
                return other.file == info.file;
            });
            manifest.appendScreenshot(info);
        }
        persist();
    }

    void
    RVMFile::copyMedia(const RVMFile &source)
    {
        requireWritable();

        const auto from = source.root() / mediaDir;
        if (!fs::is_directory(from)) return;

        copyFolder(from, root() / mediaDir);
    }

    void
    RVMFile::copyFile(const fs::path &from, const fs::path &to)
    {
#ifdef __APPLE__

        // Clones the file on APFS and makes an ordinary copy everywhere else. Expects a new file.
        fs::remove(to);
        if (copyfile(fs::canonical(from).c_str(), to.c_str(), nullptr, COPYFILE_CLONE) == 0) return;
#endif
        fs::copy_file(from, to, fs::copy_options::overwrite_existing);
    }

    void
    RVMFile::copyFolder(const fs::path &from, const fs::path &to)
    {
        fs::create_directories(to);

        for (const auto &entry : fs::directory_iterator(from)) {

            const auto target = to / entry.path().filename();
            if (entry.is_directory()) copyFolder(entry.path(), target); else copyFile(entry.path(), target);
        }
    }

    std::vector<std::pair<fs::path, fs::path>>
    RVMFile::discFiles(const fs::path &image)
    {
        std::vector<std::pair<fs::path, fs::path>> result = {{ image, image.filename() }};
        if (utl::lowercased(image.extension().string()) != ".cue") return result;

        const auto folder = image.parent_path();
        std::ifstream sheet(image);
        if (!sheet) throw IOError(IOError::FILE_CANT_READ, image);

        for (string line; std::getline(sheet, line);) {

            // Skip the byte order mark which some programs write
            if (line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);

            // Find the lines naming a file. The name is enclosed in quotes if it contains spaces.
            std::istringstream ss(line);
            string cmd, name;
            ss >> cmd >> std::ws;
            if (utl::lowercased(cmd) != "file") continue;
            if (ss.peek() == '"') { ss.get(); std::getline(ss, name, '"'); } else { ss >> name; }

            // Look up the file in the same way the emulator does (see CdImage::locate)
            auto file = folder / name;
            auto target = fs::path(name).lexically_normal();

            if (!fs::is_regular_file(file)) {

                const auto pos = name.find_last_of("/\\");
                const auto plain = utl::lowercased(pos == string::npos ? name : name.substr(pos + 1));

                file.clear();
                for (const auto &entry : fs::directory_iterator(folder.empty() ? "." : folder)) {
                    if (utl::lowercased(entry.path().filename().string()) == plain) file = entry.path();
                }
                if (file.empty()) throw IOError(IOError::FILE_NOT_FOUND, folder / name);
                target = file.filename();
            }

            // Files located somewhere else are moved next to the sheet, where they are found, too
            if (target.is_absolute() || *target.begin() == "..") target = file.filename();

            // A file may contain several tracks
            const auto known = std::ranges::any_of(result, [&](const auto &it) { return it.second == target; });
            if (!known) result.push_back({ file, target });
        }
        return result;
    }

    fs::path
    RVMFile::importDisc(const fs::path &image, const fs::path &mediaFolder)
    {
        if (!fs::is_regular_file(image)) throw IOError(IOError::FILE_NOT_FOUND, image);
        const auto files = discFiles(image);

        // Checks for a copy of the disc. Copies keep the size and the modification date.
        auto holdsDisc = [&](const fs::path &folder) {

            return std::ranges::all_of(files, [&](const auto &it) {

                const auto copy = folder / it.second;
                if (!fs::is_regular_file(copy) || fs::file_size(copy) != fs::file_size(it.first)) return false;

                // Some file systems round the date
                const auto diff = fs::last_write_time(copy) - fs::last_write_time(it.first);
                return diff <= std::chrono::seconds(2) && diff >= -std::chrono::seconds(2);
            });
        };

        // Find a free folder
        const auto name = image.stem().string();
        auto folder = mediaFolder / name;
        for (isize nr = 2; fs::exists(folder); nr++) {

            if (holdsDisc(folder)) return folder / image.filename();
            folder = mediaFolder / (name + std::to_string(nr));
        }

        // Copy under a temporary name, so that an incomplete disc never shows up
        const auto tmp = mediaFolder / ("." + folder.filename().string() + ".tmp");
        fs::remove_all(tmp);

        try {

            for (const auto &[from, to] : files) {

                fs::create_directories((tmp / to).parent_path());
                copyFile(from, tmp / to);
                fs::permissions(tmp / to, fs::perms::owner_write, fs::perm_options::add);
                fs::last_write_time(tmp / to, fs::last_write_time(from));
            }
            fs::rename(tmp, folder);

        } catch (...) {

            std::error_code ec;
            fs::remove_all(tmp, ec);
            throw;
        }
        return folder / image.filename();
    }

    void
    RVMFile::copySnapshots(const RVMFile &source)
    {
        requireWritable();

        const auto &list = source.getManifest().snapshots.get();
        if (list.empty()) return;

        const auto from = source.root() / snapshotDir;
        const auto to = root() / snapshotDir;
        fs::create_directories(to);

        for (const auto &info : list) {

            fs::copy_file(from / info.binary, to / info.binary, fs::copy_options::overwrite_existing);
            if (!info.screenshot.empty()) {
                fs::copy_file(from / info.screenshot, to / info.screenshot, fs::copy_options::overwrite_existing);
            }

            // The files keep their names, which the manifest refers to
            manifest.appendSnapshot(info);
        }
        persist();
    }

    void
    RVMFile::tidyUp()
    {
        std::error_code ec;
        const auto workspace = root() / workspaceDir;
        const auto snapshots = root() / snapshotDir;
        const auto screenshots = root() / screenshotDir;

        auto present = [&](const fs::path &base, const fs::path &file) {

            if (file.empty() || file.is_absolute()) return false;

            std::error_code ignore;
            return fs::is_regular_file(base / file, ignore);
        };

        // Remove snapshots with a missing binary
        std::erase_if(manifest.snapshots.get(), [&](const SnapshotInfo &info) {

            if (present(snapshots, info.binary)) return false;

            logmsg(LOG_WARN, "Dropping snapshot %s: '%s' is missing.\n",
                     info.uuid.toString().c_str(), info.binary.string().c_str());
            return true;
        });

        // Check for snapshots with a missing screenshot
        for (auto &info: manifest.snapshots.get()) {

            if (!info.screenshot.empty() && !present(snapshots, info.screenshot)) {

                logmsg(LOG_WARN, "Snapshot %s: dropping missing screenshot '%s'.\n",
                        info.uuid.toString().c_str(), info.screenshot.string().c_str());
                info.screenshot.clear();
            }
        }

        // The VM's own screenshot depicts the workspace and is filed with it
        if (!manifest.screenshot.empty() && !present(workspace, manifest.screenshot)) {

            logmsg(LOG_WARN, "Dropping missing screenshot '%s'.\n", manifest.screenshot.string().c_str());
            manifest.screenshot.clear();
        }

        // Remove screenshots with a missing file
        std::erase_if(manifest.screenshots, [&](const ScreenshotInfo &info) {

            if (present(screenshots, info.file)) return false;

            logmsg(LOG_WARN, "Dropping screenshot %s: '%s' is missing.\n",
                     info.uuid.toString().c_str(), info.file.string().c_str());
            return true;
        });

        /* List the images in the screenshots folder the manifest doesn't know
         * about. Older versions stored screenshots without listing them, and
         * users may drop in images themselves. Unlike unreferenced snapshot
         * files, these are kept: an image is useful without an entry.
         */
        if (fs::is_directory(screenshots, ec)) {

            std::set<fs::path> listed;
            for (const auto &info : manifest.screenshots) listed.insert(info.file);

            for (const auto &entry : fs::directory_iterator(screenshots, ec)) {

                if (!entry.is_regular_file() || !isScreenshotFile(entry.path())) continue;

                const auto file = entry.path().filename();
                if (listed.contains(file)) continue;

                // Date the screenshot by the file's modification time
                auto created = std::time(nullptr);
                if (auto ftime = fs::last_write_time(entry.path(), ec); !ec) {

                    auto sys = std::chrono::system_clock::now() + (ftime - fs::file_time_type::clock::now());
                    created = std::chrono::system_clock::to_time_t(
                        std::chrono::time_point_cast<std::chrono::system_clock::duration>(sys));
                }

                logmsg(LOG_INFO, "Adding unlisted screenshot '%s'.\n", file.string().c_str());
                manifest.appendScreenshot({
                    .uuid = screenshotUUID(file),
                    .name = "",
                    .created = created,
                    .modified = created,
                    .file = file
                });
            }
        }

        // Remove orphaned snapshot binaries
        if (!fs::is_directory(snapshots, ec)) return;

        std::set<fs::path> claimed;
        for (const auto &info: manifest.snapshots.get()) {

            claimed.insert(info.binary);
            if (!info.screenshot.empty()) claimed.insert(info.screenshot);
        }

        std::vector<fs::path> orphans;
        for (const auto &entry: fs::recursive_directory_iterator(snapshots, ec)) {

            if (!entry.is_regular_file()) continue;
            if (claimed.contains(entry.path().lexically_relative(snapshots))) continue;

            orphans.push_back(entry.path());
        }

        for (const auto &orphan: orphans) {

            logmsg(LOG_WARN, "Deleting unreferenced snapshot file '%s'.\n",
                    orphan.filename().string().c_str());
            fs::remove(orphan, ec);
        }
    }
}
