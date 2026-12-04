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
#include "CapsuleFile.h"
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
#include <set>

namespace retro::vault {

    namespace fs = std::filesystem;
    using utl::IOError;

    /* A capsule is identified by its suffix alone: a directory named
     * *.rcap. This never has to look inside and never has to stat.
     *
     * A directory carrying an extension is valid on every platform we build
     * for: it is the macOS bundle convention (.app, .rtfd), and Win32 forbids
     * only a *trailing* period, not an interior one.
     *
     * As with any other format here, this classifies without validating. A
     * '.rcap' holding no manifest is reported as a capsule and then fails
     * to open with VM_NO_MANIFEST, which says more than "unknown file type"
     * would.
     */
    optional<ImageInfo>
    CapsuleFile::about(const fs::path &path)
    {
        if (utl::lowercased(path.extension().string()) == suffix) {
            return {{ ImageType::VM, ImageFormat::CAPSULE }};
        }

        return {};
    }

    std::vector<string>
    CapsuleFile::describeImage() const noexcept
    {
        return {
            manifest.name.empty() ? "Virtual Machine" : manifest.name,
            PlatformEnum::key(manifest.platform),
            std::format("{} Snapshot{}", manifest.numSnapshots(),
                        manifest.numSnapshots() != 1 ? "s" : "")
        };
    }

    u64
    CapsuleFile::hash(HashAlgorithm algorithm) const
    {
        const auto id = manifest.uuid.toString() + "@" + std::to_string(manifest.generation);
        return Hashable::hash((const u8 *)id.data(), isize(id.size()), algorithm);
    }

    CapsuleFile::CapsuleFile(CreateTag, const fs::path &path) {
        init(Create, path);
    }

    CapsuleFile::CapsuleFile(OpenTag, const fs::path &path) {
        init(Open, path);
    }

    CapsuleFile::CapsuleFile(CloneTag, const fs::path &path, const fs::path &clone) {
        init(Clone, path, clone);
    }

    void
    CapsuleFile::init(CapsuleFile::CreateTag, const fs::path &path) {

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
        manifest.uuid = utl::UUID::v4();
        manifest.created = std::time(nullptr);
        manifest.modified = manifest.created;

        // Save changes
        persist();
    }

    void
    CapsuleFile::init(CapsuleFile::OpenTag, const fs::path &path) {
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

        /* A capsule is a directory, and only a directory.
         *
         * about() classifies by the suffix alone, so anything at all can
         * arrive here wearing a '.rcap'. The one case worth naming is a ZIP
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
    CapsuleFile::init(CloneTag, const fs::path &path, const fs::path &clonePath) {
        // Open the source capsule
        CapsuleFile src(path);

        // Create this capsule. init(Create) settles the clone's suffix, so
        // getSourcePath() -- not clonePath -- is the name it ends up under.
        init(Create, clonePath);

        // Copy the source machine's tree into ours
        fs::copy(src.root(), root(),
                 fs::copy_options::recursive | fs::copy_options::overwrite_existing);

        // Update the manifest
        manifest.load(root() / Manifest::fileName);

        // Assign a new UUID to distinguish the clone from the source
        manifest.uuid = utl::UUID::v4();

        // Drop any metadata and make the clone writable
        manifest.meta.reset();
        manifest.readOnly = false;

        // Write changes back to the capsule
        persist();
    }

    void
    CapsuleFile::persist()
    {
        // Only proceed if we have write permission
        if (isReadOnly()) throw ImageError(ImageError::VM_READ_ONLY);

        // Make sure that a consistent machine is written
        tidyUp();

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
    CapsuleFile::readManifest()
    {
        const auto file = root() / Manifest::fileName;

        if (!fs::exists(file)) throw ImageError(ImageError::VM_NO_MANIFEST);
        manifest = Manifest(file);
    }

    bool
    CapsuleFile::isOutdated() const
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
    CapsuleFile::screenshotPath(const ScreenshotInfo &info) const
    {
        return root() / screenshotDir / info.file;
    }

    ScreenshotInfo
    CapsuleFile::addScreenshot(const u8 *data, isize size, const string &extension)
    {
        if (isReadOnly()) throw ImageError(ImageError::VM_READ_ONLY);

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
            .uuid = utl::UUID::v4(),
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
    CapsuleFile::removeScreenshot(utl::UUID uuid)
    {
        if (isReadOnly()) throw ImageError(ImageError::VM_READ_ONLY);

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
    CapsuleFile::copyScreenshots(const CapsuleFile &source)
    {
        if (isReadOnly()) throw ImageError(ImageError::VM_READ_ONLY);

        const auto &list = source.getManifest().screenshots;
        if (list.empty()) return;

        const auto to = root() / screenshotDir;
        fs::create_directories(to);

        for (const auto &info : list) {

            fs::copy_file(source.screenshotPath(info), to / info.file, fs::copy_options::overwrite_existing);
            // Replace an entry describing the same screenshot or the same file
            std::erase_if(manifest.screenshots, [&](const ScreenshotInfo &other) {
                return other.uuid == info.uuid || other.file == info.file;
            });
            manifest.appendScreenshot(info);
        }
        persist();
    }

    void
    CapsuleFile::tidyUp()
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

        // Check for a missing startup script
        if (!manifest.startup.empty() && !present(workspace, manifest.startup)) {

            logmsg(LOG_WARN, "Dropping missing startup script '%s'.\n", manifest.startup.string().c_str());
            manifest.startup.clear();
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
                    .uuid = utl::UUID::v4(),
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
