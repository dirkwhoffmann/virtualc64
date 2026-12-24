// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Images/AnyImage.h"
#include "rvbase.h"
#include "Manifest.h"
#include <utl/io.h>

namespace retro::vault {

/* This class represents a virtual machine stored in the Retro Virtual Machine
 * format (RVM). An RVM holds all assets of a virtual machine, including
 * configuration files, ROMs, media images, and snapshots.
 * A central component is the manifest, a JSON document describing the other
 * files as well as the machine itself.
 *
 * Structure of an RVM:
 *
 *  RVM
 *   |- manifest.json
 *   |- workspace (folder)
 *   |- media (folder)
 *   |- snapshots (folder)
 *   |- screenshots (folder)
 *
 * An RVM is a directory named *.rvm, and nothing else -- it is its own root().
 * Opening one costs nothing, persist() writes the manifest in place, and the
 * tree on disk is at all times the machine: there is no second copy of it to
 * unpack, repack, or lose in a crash.
 *
 * Earlier versions also stored a machine as a ZIP archive, so that an RVM
 * would be a single file rather than a folder. Finder does that part on its
 * own now -- the apps' Info.plists declare the .rvm type as a package, and
 * utl::setPackageBit() marks the folder for Macs where it is not installed --
 * and the archive cost more than it was worth: root() had to unpack the whole
 * machine before a caller could read one file from it, and persist() repacked
 * all of it on every save. With a hard drive attached, each snapshot rewrote
 * the entire disk image.
 */

class RVMFile : public AnyImage {

  public:

    static constexpr auto workspaceDir = "workspace";
    static constexpr auto mediaDir = "media";
    static constexpr auto snapshotDir = "snapshots";
    static constexpr auto screenshotDir = "screenshots";

    // The suffix an RVM is named by
    static constexpr auto suffix = ".rvm";

  private:

    // Meta information about the virtual machine
    Manifest manifest;

  public:

    struct OpenTag {};
    static constexpr OpenTag Open {};

    struct CreateTag {};
    static constexpr CreateTag Create {};

    struct CloneTag {};
    static constexpr CloneTag Clone {};

    // Analyzes the type of the provided file
    static optional<ImageInfo> about(const fs::path &path);

    // Creates an object from scratch
    RVMFile(CreateTag, const fs::path &path);

    // Creates an object from an existing file
    RVMFile(OpenTag, const fs::path &path);

    // Creates an object from a copy of an existing file
    RVMFile(CloneTag, const fs::path &path, const fs::path &clone);

    // Default constructor (defaults to Open)
    RVMFile(const fs::path &path) : RVMFile(Open, path) { }

    RVMFile(const RVMFile&) = delete;
    RVMFile& operator=(const RVMFile&) = delete;

    /* No destructor. The tree on disk is the machine, not a working copy of
     * it, so there is nothing to write back and nothing to clean up.
     */

  private:

    void init(CreateTag, const fs::path &path);
    void init(OpenTag, const fs::path &path);
    void init(CloneTag, const fs::path &path, const fs::path &clonePath);


    //
    // Methods from AnyImage
    //

  public:

    bool validateURL(const fs::path &path) const noexcept override {
        return about(path).has_value();
    }

    ImageType type() const noexcept override { return ImageType::VM; }
    ImageFormat format() const noexcept override { return ImageFormat::RVM; }
    std::vector<string> describeImage() const noexcept override;
    void save() override { persist(); }


    //
    // Methods from Hashable
    //

  public:

    /* An RVM has no bytes in memory to hash, so its identity stands in: the
     * UUID says which machine, the generation which revision of it.
     */
    u64 hash(HashAlgorithm algorithm) const override;


    //
    // Accessing the manifest
    //

  public:

    Manifest &getManifest() { return manifest; }
    const Manifest &getManifest() const { return manifest; }

    bool isReadOnly() const { return manifest.isReadOnly(); }

    // Throws VM_READ_ONLY if the RVM must not be written
    void requireWritable() const;


    //
    // Accessing assets
    //

  public:

    // Returns the path of the RVM on disk
    const fs::path &getSourcePath() const { return path; }

    // Returns the root of the RVM's file tree, which is the RVM itself
    const fs::path &root() const { return path; }

    // Writes the manifest back to the file tree
    void persist();

    // Loads the manifest from the file tree
    void readManifest();

    /* Returns the UUID of a snapshot or a screenshot. It is derived from the
     * location of the RVM and the name of the file.
     */
    utl::UUID snapshotUUID(const fs::path &binary) const;
    utl::UUID screenshotUUID(const fs::path &file) const;

    // True if another process has updated the manifest in the file tree
    bool isOutdated() const;


    //
    // Managing screenshots
    //

  public:

    // Returns the location of a screenshot file
    fs::path screenshotPath(const ScreenshotInfo &info) const;

    /* Stores an encoded image (e.g., a PNG file) in the screenshots folder
     * and lists it in the manifest. The file is named after the current date
     * and time (e.g., "2026-12-03 15.44.00.png"). Screenshots taken within
     * the same second get a number ("2026-12-03 15.44.00 (2).png").
     * 'extension' is the file extension without the dot.
     */
    ScreenshotInfo addScreenshot(const u8 *data, isize size, const string &extension);

    // Deletes a screenshot file and removes it from the manifest
    void removeScreenshot(utl::UUID uuid);

    // Copies the screenshots of another RVM into this one
    void copyScreenshots(const RVMFile &source);


    //
    // Managing media
    //

  public:

    /* The media folder holds disks, tapes, or cartridges that belong to the
     * machine without being inserted, such as the other disks of a game. The
     * folder itself is the list. Nothing is recorded in the manifest, so files
     * can be added, renamed, and deleted at any time.
     */

    // Copies the media folder of another RVM into this one
    void copyMedia(const RVMFile &source);

    /* Copies the image of a compact disc into a media folder and returns the
     * location of the copy. The image gets a folder of its own, because it may
     * consist of several files: a CUE sheet is copied together with the files
     * it refers to. If the media folder contains the same disc already,
     * nothing is copied. Throws if a file is missing or can't be copied.
     */
    static fs::path importDisc(const fs::path &image, const fs::path &mediaFolder);

  private:

    // Returns the files of a disc image and their locations inside the folder of the copy
    static std::vector<std::pair<fs::path, fs::path>> discFiles(const fs::path &image);

    /* Copies a file or a folder. If the file system supports it, the files are
     * cloned, which takes neither time nor space, no matter how large they are.
     */
    static void copyFile(const fs::path &from, const fs::path &to);
    static void copyFolder(const fs::path &from, const fs::path &to);

  public:


    //
    // Managing snapshots
    //

  public:

    // Copies the snapshots of another RVM into this one
    void copySnapshots(const RVMFile &source);

private:

    /* Derives the UUIDs of the machine, the snapshots, and the screenshots.
     * The same file always gets the same UUID, no matter how often or in which
     * process the RVM is opened. Moving an RVM changes all of them.
     */
    void assignUUIDs();
    utl::UUID deriveUUID(const fs::path &file = {}) const;

    // Reconciles the manifest with the contents of the root folder
    void tidyUp();
};

}
