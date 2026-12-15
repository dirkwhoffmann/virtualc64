// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "SnapshotPool.h"
#include "rvbase.h"
#include "utl/types/UUID.h"

namespace retro::vault {

/* Editorial information about a preinstalled showcase machine: who made the
 * production and what it is. It describes the showcase, not the virtual
 * machine, so it is absent on ordinary machines -- cloning a showcase drops it
 * (see RVMFile::init(CloneTag)), and that is precisely what turns the copy
 * into a standard VM.
 */
struct Meta {

    string author {};
    string description {};
};

/* A screenshot stored in the RVM's screenshots folder. The file is named
 * after the date the screenshot was taken (see RVMFile::addScreenshot),
 * which keeps the folder readable in Finder.
 */
struct ScreenshotInfo {

    utl::UUID uuid; // Not saved (see Manifest::uuid)
    string name;
    time_t created = 0;
    time_t modified = 0;
    fs::path file;
};

struct Manifest {

    // The name of the manifest file inside an RVM
    static constexpr auto fileName = "manifest.json";

    /* Value of the 'format' field. A JSON file is a manifest only if it
     * carries this marker, which tells it apart from any other JSON file.
     */
    static constexpr auto formatId = "retro-virtual-machine";

    /* UUIDs are not part of the manifest file. RVMFile derives them from the
     * location of the machine and the names of the files inside (see
     * RVMFile::assignUUIDs). Hence, copying a machine in any way, including in
     * Finder, never results in duplicates. They are zero in a manifest that
     * has been loaded without an RVMFile.
     */
    utl::UUID uuid {};

    // General
    string version {};
    Platform platform {};
    string name {};
    time_t created = 0;
    time_t modified = 0;

    /* Counts writes to the RVM. Bumped by every persist().
     *
     * Silicium and a running SiC64 instance work on the same root folder but
     * hold their own copy of this manifest, so either can be looking at data
     * the other has already replaced. Comparing generations is how an instance
     * tells: a number below what is on disk (or below what the other side
     * reports over RPC) means the copy in memory is outdated and has to be
     * re-read before it is used or written back.
     *
     * A timestamp would not do -- 'modified' has one-second resolution, and
     * two saves inside the same second are exactly the case that matters.
     */
    isize generation = 0;

    /* Write-protects the machine. Set on the preinstalled showcases, but the
     * two notions are independent: what a machine *is* follows from the meta
     * entry (see isPreinstalled()), whereas this governs only whether it may
     * be written.
     */
    bool readOnly = false;

    // Present on showcase machines only (see the type description)
    optional<Meta> meta;

    // Attachments
    fs::path screenshot {};

    /* Snapshots, newest first (SnapshotPool::insert keeps that order).
     *
     * One pool for everything. A snapshot taken on hibernation and one the
     * user asked for are the same thing -- a captured machine state -- and
     * telling them apart bought nothing but a second copy of every lookup,
     * every counter and every removal.
     */
    SnapshotPool snapshots;

    // Screenshots, newest first (as the snapshots)
    std::vector<ScreenshotInfo> screenshots;


    //
    // Initializing
    //

    explicit Manifest();
    explicit Manifest(fs::path path) : Manifest() { load(path); }
    explicit Manifest(std::istream &stream) : Manifest() { load(stream); }
    explicit Manifest(const char *buf, isize len) : Manifest() { load(buf, len); }
    explicit Manifest(const std::vector<u8> &vec) : Manifest() { load(vec); }


    //
    // Debugging
    //

    void dump(std::ostream &os) const;
    void dump(std::ostream &os, const SnapshotInfo &info) const;
    void dump(std::ostream &os, const ScreenshotInfo &info) const;


    //
    // Querying properties
    //

    bool isAmiga() const { return platform == Platform::AMIGA; }
    bool isC64() const { return platform == Platform::C64; }
    bool isAtari2600() const { return platform == Platform::ATARI2600; }

    /* Preinstalled showcases are exactly the machines carrying editorial data,
     * so this is derived from the meta entry rather than tracked separately.
     * Cloning drops that entry (see RVMFile::init(CloneTag)), which is what
     * makes the copy an ordinary machine -- with nothing else to keep in sync.
     */
    bool isPreinstalled() const { return meta.has_value(); }

    bool isReadOnly() const { return readOnly; }


    //
    // Managing snapshots
    //

    isize numSnapshots() const { return snapshots.size(); }

    SnapshotInfo *lookupSnapshot(utl::UUID uuid) { return snapshots.get(uuid); }
    const SnapshotInfo *lookupSnapshot(utl::UUID uuid) const { return snapshots.get(uuid); }
    SnapshotInfo *lookupSnapshot(isize nr) { return snapshots.get(nr); }
    const SnapshotInfo *lookupSnapshot(isize nr) const { return snapshots.get(nr); }

    // The pool is ordered newest first, so the latest snapshot is the first one
    SnapshotInfo *lookupLatestSnapshot() { return snapshots.get(isize(0)); }
    const SnapshotInfo *lookupLatestSnapshot() const { return snapshots.get(isize(0)); }

    void appendSnapshot(const SnapshotInfo &info) { snapshots.insert(info); }

    bool removeSnapshot(utl::UUID uuid) { return snapshots.remove(uuid); }
    bool removeSnapshot(isize nr) { return snapshots.remove(nr); }
    bool removeFirstSnapshot() { return snapshots.removeFirst(); }
    bool removeLastSnapshot() { return snapshots.removeLast(); }


    //
    // Managing screenshots
    //

    isize numScreenshots() const { return isize(screenshots.size()); }

    ScreenshotInfo *lookupScreenshot(utl::UUID uuid);
    const ScreenshotInfo *lookupScreenshot(utl::UUID uuid) const;

    // Inserts a screenshot, keeping the list sorted by date (newest first)
    void appendScreenshot(const ScreenshotInfo &info);

    bool removeScreenshot(utl::UUID uuid);


    //
    // Loading and saving
    //

    void load(fs::path path);
    void load(std::istream &stream);
    void load(const char *buf, isize len);
    void load(const std::vector<u8> &vec);
    void save(fs::path path) const;
};

}
