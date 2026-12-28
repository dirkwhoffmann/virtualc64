// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#pragma once

#include "C64Types.h"
#include "utl/hints.h"
#include "utl/types/UUID.h"
#include "MsgQueue.h"
#include "Thread.h"

// Components
#include "Keyboard.h"
#include "Memory.h"
#include "DriveMemory.h"
#include "FlashRom.h"
#include "VICII.h"
#include "SIDBridge.h"
#include "TOD.h"
#include "CIA.h"
#include "CPU.h"

// Ports
#include "AudioPort.h"
#include "VideoPort.h"
#include "ControlPort.h"
#include "PowerPort.h"
#include "ExpansionPort.h"
#include "SerialPort.h"
#include "UserPort.h"

// Peripherals
#include "Drive.h"
#include "ParallelCable.h"
#include "Datasette.h"
#include "Mouse.h"
#include "Monitor.h"
#include "ShaderSettings.h"

// Cartridges
#include "Cartridge.h"
#include "CustomCartridges.h"

// Media files
#include "Snapshot.h"
#include "Media/T64File.h"
#include "Media/D64File.h"
#include "Media/G64File.h"
#include "Media/PRGFile.h"
#include "Media/P00File.h"
#include "Media/RomFile.h"
#include "Media/TAPFile.h"
#include "Media/CRTFile.h"
#include "FileSystems/CBM/FileSystem.h"

// Misc
#include "Host.h"
#include "RegressionTester.h"
#include "LogicAnalyzer.h"
#include "BeamTraps.h"
#include "RemoteManager.h"
#include "RetroShell.h"
#include "RshServer.h"

namespace retro::vault {

    class RVMFile;
}

namespace retro::vault::cbm {

    class FileSystem;
}

using retro::vault::cbm::FileSystem;

namespace vc64 {

//
// Macros and constants
//

// Checks the category of an event slot
static constexpr bool isPrimarySlot(isize s) { return s <= SLOT_SEC; }
static constexpr bool isSecondarySlot(isize s) { return s > SLOT_SEC && s <= SLOT_TER; }
static constexpr bool isTertiarySlot(isize s) { return s > SLOT_TER; }

// Time stamp used for messages that never trigger
static constexpr Cycle NEVER = INT64_MAX;

// Inspection interval in seconds (interval between INS_xxx events)
static constexpr double inspectionInterval = 0.1;


class C64 final : public ConfigurableComponent {

    friend class Emulator;

    Descriptions descriptions = {
        {
            .type           = Class::C64,
            .name           = "C64",
            .description    = "Commodore 64",
            .shell          = "c64"
        },
        {
            .type           = Class::C64,
            .name           = "C64[run-ahead]",
            .description    = "Commodore 64",
            .shell          = ""
        }
    };

    Options options = {

        Opt::C64_WARP_BOOT,
        Opt::C64_WARP_MODE,
        Opt::C64_SPEED_BOOST,
        Opt::C64_VSYNC,
        Opt::C64_RUN_AHEAD
    };
    
private:

    // The current configuration
    C64Config config = {};

    // Result of the latest inspection
    mutable EventSlotInfo slotInfo[SLOT_COUNT];


    //
    // Subcomponents
    //

public:

    // Host system information
    Host host = Host(*this);

    // Components
    Memory mem = Memory(*this);
    CPU cpu = CPU(CPUModel::MOS_6510, *this);
    CIA1 cia1 = CIA1(*this);
    CIA2 cia2 = CIA2(*this);
    VICII vic = VICII(*this);
    SIDBridge sidBridge = SIDBridge(*this);

    // Ports
    AudioPort audioPort = AudioPort(*this);
    VideoPort videoPort = VideoPort(*this);
    PowerPort supply = PowerPort(*this);
    ControlPort port1 = ControlPort(*this, PORT_1);
    ControlPort port2 = ControlPort(*this, PORT_2);
    ExpansionPort expansionport = ExpansionPort(*this);
    SerialPort iec = SerialPort(*this);
    UserPort userPort = UserPort(*this);

    // Peripherals
    Keyboard keyboard = Keyboard(*this);
    Drive drive8 = Drive(*this, 0);
    Drive drive9 = Drive(*this, 1);
    ParCable parCable = ParCable(*this);
    Datasette datasette = Datasette(*this);
    Monitor monitor = Monitor(*this);
    
    // Gateway to the GUI
    MsgQueue msgQueue = MsgQueue();

    /* Settings of the shaders in the GUI. This is not a subcomponent, because
     * each subcomponent adds a header to the snapshot format.
     */
    ShaderSettings shaderSettings = ShaderSettings(msgQueue);

    // Misc
    RetroShell retroShell = RetroShell(*this, 0);
    RetroShell rshShell = RetroShell(*this, 1);
    RetroShell rpcShell = RetroShell(*this, 2);
    RemoteManager remoteManager = RemoteManager(*this);
    RegressionTester regressionTester = RegressionTester(*this);
    LogicAnalyzer logicAnalyzer = LogicAnalyzer(*this);

    // Debugging aid (not a subcomponent, as it is not part of the machine state)
    BeamTraps beamTraps = BeamTraps(*this);


    //
    // Event scheduler
    //

public:

    // Trigger cycle
    Cycle trigger[SLOT_COUNT] = { };

    // The event identifier
    EventID eventid[SLOT_COUNT] = { };

    // An optional data value
    i64 data[SLOT_COUNT] = { };

    // Next trigger cycle
    Cycle nextTrigger = NEVER;


    //
    // Emulator thread
    //

private:

    /* Run loop flags. This variable is checked at the end of each runloop
     * iteration. Most of the time, the variable is 0 which causes the runloop
     * to repeat. A value greater than 0 means that one or more runloop control
     * flags are set. These flags are flags processed and the loop either
     * repeats or terminates depending on the provided flags.
     */
    RunLoopFlags flags = 0;


    //
    // Storage
    //

private:

    typedef struct { Cycle trigger; i64 payload; } Alarm;
    std::vector<Alarm> alarms;

    // The RVM the machine is stored in (see loadVm and saveVmAs)
    std::unique_ptr<retro::vault::RVMFile> rvm;

public:

    // The number of snapshots an RVM keeps by default
    static constexpr isize defaultSnapshotLimit = 16;

private:

    // The number of snapshots an RVM keeps (the oldest ones go first)
    isize snapshotLimit = defaultSnapshotLimit;


    //
    // State
    //

public:

    // The total number of frames drawn since power up
    u64 frame = 0;

    // The currently drawn scanline (first scanline = 0)
    u16 scanline = 0;

    // The currently executed scanline cycle (first cylce = 1)
    u8 rasterCycle = 1;

private:

    /* Indicates whether C64 is running in ultimax mode. Ultimax mode can be
     * enabled by external cartridges by pulling game line low and keeping
     * exrom line high. In ultimax mode, most of the C64's RAM and ROM is
     * invisible.
     */
    bool ultimax = false;

    /* Indicates if headless mode is activated. If yes, the pixel drawing code
     * is skipped. Headless mode is used to accelerate warp mode and to speed
     * up the computation of some frames in run-ahead mode.
     */
    bool headless = false;

    /* Indicates whether the state has been altered by an external event.
     * This flag is used to determine whether the run-ahead instance needs to
     * be recreated.
     */
    // bool isDirty = false;
    
    // Duration of a CPU cycle in 1/10 nano seconds
    i64 durationOfOneCycle;

    // Target address for step mode
    std::optional<u16> stepTo = { };


    //
    // Static methods
    //

public:

    // Returns a version string for this release
    static string version();

    // Returns a version string for the supported snapshot format
    static string snapshotVersion();

    // Returns a build number string for this release
    static string build();

    // Returns a textual description for an event
    static const char *eventName(EventSlot slot, EventID id);

    // Converts a time span to an (approximate) cycle count
    static Cycle usec(isize delay) { return Cycle(delay * 1LL); }
    static Cycle msec(isize delay) { return Cycle(delay * 1000LL); }
    static Cycle sec(double delay) { return Cycle(delay * 1000000LL); }


    //
    // Methods
    //

public:

    C64(class Emulator& ref, isize id);
    ~C64();

    bool isRunAheadInstance() const { return objid == 1; }
    
private:

    void initialize();


    //
    // Operators
    //

public:

    C64& operator= (const C64& other) {

        CLONE(mem)
        CLONE(cpu)
        CLONE(cia1)
        CLONE(cia2)
        CLONE(vic)
        CLONE(sidBridge)
        CLONE(audioPort)
        CLONE(videoPort)
        CLONE(supply)
        CLONE(port1)
        CLONE(port2)
        CLONE(expansionport)
        CLONE(iec)
        CLONE(userPort)
        CLONE(keyboard)
        CLONE(drive8)
        CLONE(drive9)
        CLONE(parCable)
        CLONE(datasette)
        CLONE(monitor)
        CLONE(retroShell)
        CLONE(regressionTester)

        CLONE_ARRAY(trigger)
        CLONE_ARRAY(eventid)
        CLONE_ARRAY(data)
        CLONE(nextTrigger)
        CLONE(frame)
        CLONE(scanline)
        CLONE(rasterCycle)
        CLONE(ultimax)

        CLONE(durationOfOneCycle)

        CLONE(config)

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    template <class T>
    void serialize(T& worker)
    {
        if (isSoftResetter(worker)) return;

        // The beam trap slot is left out to keep the snapshot format
        static_assert(SLOT_BTR == SLOT_COUNT - 1);
        for (isize i = 0; i < SLOT_BTR; i++) worker << trigger[i];
        for (isize i = 0; i < SLOT_BTR; i++) worker << eventid[i];
        for (isize i = 0; i < SLOT_BTR; i++) worker << data[i];

        worker

        << nextTrigger
        << frame
        << scanline
        << rasterCycle
        << ultimax;

        if (isResetter(worker)) return;

        worker

        << durationOfOneCycle

        << config.warpBoot
        << config.warpMode
        << config.vsync
        << config.speedBoost
        << config.runAhead;
    }

    void operator << (SerResetter &worker) override;
    void operator << (SerChecker &worker) override { serialize(worker); }
    void operator << (SerCounter &worker) override { serialize(worker); }
    void operator << (SerReader &worker) override { serialize(worker); }
    void operator << (SerWriter &worker) override { serialize(worker); }


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }
    string prefix(long, const std::source_location &) const override;
    
private:

    void _dump(Category category, std::ostream &os) const override;

    void _willReset(bool hard) override;
    void _didReset(bool hard) override;
    void _didLoad() override;
    void _checkReady() const override;
    void _powerOn() override;
    void _powerOff() override;
    void _run() override;
    void _pause() override;
    void _halt() override;
    void _warpOn() override;
    void _warpOff() override;
    void _trackOn() override;
    void _trackOff() override;


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<C64Info> info = utl::Backed<C64Info>([this] { return cacheInfo(); });

    C64Info cacheInfo() const;

    u64 getAutoInspectionMask() const;
    void setAutoInspectionMask(u64 mask);


    //
    // Methods from Configurable
    //

public:

    const C64Config &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;

    // These functions also take care of the shader settings
    void resetConfigItems(const class Defaults &defaults, isize objid = 0) override;
    using ConfigurableComponent::exportConfig;
    void exportConfig(std::ostream &ss, bool diff = false, std::vector<Class> exclude = {}) const override;
    
    // Exports the current configuration to a script file
    // void exportConfig(const fs::path &path) const;
    // void exportConfig(std::ostream &stream) const;


    //
    // Main API for configuring the emulator
    //

public:

    // Queries an option
    i64 get(Opt opt, isize objid = 0) const;

    // Checks an option
    void check(Opt opt, i64 value, const std::vector<isize> objids = { });

    // Sets an option
    void set(Opt opt, i64 value, const std::vector<isize> objids = { });

    // Convenience wrappers
    void set(Opt opt, const string &value, const std::vector<isize> objids = { });
    void set(const string &opt, const string &value, const std::vector<isize> objids = { });

    // Applies a list of option values
    void set(const OptionList &options);

    // Configures the emulator to match a specific C64 model
    void set(ModelPreset model);

    // Configures the monitor to match a monitor type
    void set(MonitorPreset monitor);

    // Configures the emulator for a usage profile
    void set(ProfilePreset profile);

    // Returns the option values of a preset
    static OptionList presetOptions(ModelPreset model);
    static OptionList presetOptions(MonitorPreset monitor);
    static OptionList presetOptions(ProfilePreset profile);

public: // private

    // Returns the target component for an option
    Configurable *routeOption(Opt opt, isize objid);
    const Configurable *routeOption(Opt opt, isize objid) const;

    // Overrides a config option if the corresponding debug option is enabled
    i64 overrideOption(Opt opt, i64 value) const;


    //
    // Analyzing
    //

public:


    // Ultimax mode
    bool getUltimax() const { return ultimax; }
    void setUltimax(bool b) { ultimax = b; }

    // Headless mode
    bool getHeadless() const { return headless; }
    void setHeadless(bool value) { headless = value; }

    // Returns the native refresh rate (differs between PAL and NTSC)
    double nativeRefreshRate() const;

    // Returns the native clock frequency (differs between PAL and NTSC)
    i64 nativeClockFrequency() const;

    // Returns the emulated refresh rate
    double refreshRate() const;

    // Returns the clock frequency based on the emulated refresh rate
    i64 clockFrequency() const;
    

    //
    // Emulating
    //

public:
    
    // Updates the clock frequency and all variables derived from it
    void updateClockFrequency();

private:

    // Called by the Emulator class in it's own update function
    void update(CmdQueue &queue);

    // Emulates a frame
    void computeFrame();
    void computeFrame(bool headless);
    void computeFrameHeadless() { computeFrame(true); }
    template <bool, bool, bool> void execute();
    template <bool, bool, bool> alwaysinline void executeCycle();
    void processFlags();

    // Fast-forward the run-ahead instance
    void fastForward(isize frames);


    //
    // Controlling the run loop
    //

public:

    /* Sets or clears a flag for controlling the run loop. The functions are
     * thread-safe and can be called safely from outside the emulator thread.
     */
    void setFlag(u32 flags);
    void clearFlag(u32 flags);

    // Convenience wrappers
    void signalBreakpoint() { setFlag(RL::BREAKPOINT); }
    void signalWatchpoint() { setFlag(RL::WATCHPOINT); }
    void signalJammed() { setFlag(RL::CPU_JAM); }
    void signalBeamtrap() { setFlag(RL::BEAMTRAP); }
    void signalStop() { setFlag(RL::STOP); }

private:

    // Invoked after executing the last cycle of a scanline
    void endScanline();

    // Invoked after executing the last scanline of a frame
    void endFrame();


    //
    // Managing commands and events
    //

public:

    // Processes a command from the command queue
    void processCommand(const Command &cmd);

    // Processes all pending events
    void processEvents(Cycle cycle);

    // Returns true iff the specified slot contains any event
    template<EventSlot s> bool hasEvent() const { return this->eventid[s] != (EventID)0; }

    // Returns true iff the specified slot contains a specific event
    template<EventSlot s> bool hasEvent(EventID id) const { return this->eventid[s] == id; }

    // Returns true iff the specified slot contains a pending event
    template<EventSlot s> bool isPending() const { return this->trigger[s] != NEVER; }

    // Returns true iff the specified slot contains a due event
    template<EventSlot s> bool isDue(Cycle cycle) const { return cycle >= this->trigger[s]; }

    // Schedules an event in certain ways
    template<EventSlot s> void scheduleAbs(Cycle cycle, EventID id)
    {
        this->trigger[s] = cycle;
        this->eventid[s] = id;

        if (cycle < nextTrigger) nextTrigger = cycle;

        if constexpr (isTertiarySlot(s)) {
            if (cycle < trigger[SLOT_TER]) trigger[SLOT_TER] = cycle;
        }
        if constexpr (isSecondarySlot(s) || isTertiarySlot(s)) {
            if (cycle < trigger[SLOT_SEC]) trigger[SLOT_SEC] = cycle;
        }
    }

    template<EventSlot s> void scheduleAbs(Cycle cycle, EventID id, i64 data)
    {
        scheduleAbs<s>(cycle, id);
        this->data[s] = data;
    }

    template<EventSlot s> void rescheduleAbs(Cycle cycle)
    {
        trigger[s] = cycle;
        if (cycle < nextTrigger) nextTrigger = cycle;

        if constexpr (isTertiarySlot(s)) {
            if (cycle < trigger[SLOT_TER]) trigger[SLOT_TER] = cycle;
        }
        if constexpr (isSecondarySlot(s) || isTertiarySlot(s)) {
            if (cycle < trigger[SLOT_SEC]) trigger[SLOT_SEC] = cycle;
        }
    }

    template<EventSlot s> void scheduleImm(EventID id)
    {
        scheduleAbs<s>(cpu.clock, id);
    }

    template<EventSlot s> void scheduleImm(EventID id, i64 data)
    {
        scheduleAbs<s>(cpu.clock, id);
        this->data[s] = data;
    }

    template<EventSlot s> void scheduleRel(Cycle cycle, EventID id) {
        scheduleAbs<s>(cpu.clock + cycle, id);
    }

    template<EventSlot s> void scheduleRel(Cycle cycle, EventID id, i64 data) {
        scheduleAbs<s>(cpu.clock + cycle, id, data);
    }

    template<EventSlot s> void rescheduleRel(Cycle cycle) {
        rescheduleAbs<s>(cpu.clock + cycle);
    }

    template<EventSlot s> void scheduleInc(Cycle cycle, EventID id)
    {
        scheduleAbs<s>(trigger[s] + cycle, id);
    }

    template<EventSlot s> void scheduleInc(Cycle cycle, EventID id, i64 data)
    {
        scheduleAbs<s>(trigger[s] + cycle, id);
        this->data[s] = data;
    }

    template<EventSlot s> void rescheduleInc(Cycle cycle)
    {
        rescheduleAbs<s>(trigger[s] + cycle);
    }

    template<EventSlot s> void cancel()
    {
        eventid[s] = (EventID)0;
        data[s] = 0;
        trigger[s] = NEVER;
    }

private:

    // Services an inspection event
    void processINSEvent();


    //
    // Owning an RVM
    //

public:

    // Returns the RVM the machine is stored in, or nullptr
    const retro::vault::RVMFile *getRVM() const { return rvm.get(); }

    /* Opens an RVM and makes it the machine's RVM. Then loads its workspace.
     * If a snapshot is given, it is restored afterwards. Nothing changes if
     * the RVM cannot be opened or has no such snapshot.
     */
    void loadVm(const fs::path &path, const utl::UUID &snapshot = {});

    /* Saves the workspace into the machine's RVM ("Save"). This is the same
     * as hibernate(true, false).
     */
    void saveVm();

    /* Saves the machine into the RVM at the given path, and makes it the
     * machine's RVM ("Save As"). Snapshots and screenshots of the current
     * RVM are taken along. If the path names the current RVM, this is the
     * same as saveVm(). Any other existing item is refused (VM_EXISTS):
     * creating an RVM replaces what is stored under its name. The GUI is
     * told with a HIBERNATED message at the end.
     */
    void saveVmAs(const fs::path &path);

    /* Saves the workspace and/or a snapshot (including a screenshot) into the
     * machine's RVM and updates its manifest. The GUI is told with a
     * SNAPSHOT_SAVED message as soon as the snapshot is saved, and with a
     * HIBERNATED message at the end, even if nothing was requested. Throws
     * if the machine has no RVM yet.
     */
    void hibernate(bool workspace, bool snapshot);

    // Returns the machine's RVM, or throws if the machine has none
    retro::vault::RVMFile &requireRVM();

private:

    /* Makes an RVM the machine's RVM and informs the GUI (RVM_CHANGED) and
     * the RPC client (Silicium's Hub). 'reason' is "load" or "saveAs".
     */
    void adoptRVM(std::unique_ptr<retro::vault::RVMFile> newRVM, const string &reason);

public:

    /* Re-reads the manifest of the machine's RVM. Called when another
     * process (Silicium's Hub) has rewritten it. Only the manifest is re-read,
     * as the Hub changes bookkeeping only. Files the manifest no longer
     * mentions are swept by the next persist().
     */
    void reloadManifest();

private:

    /* Tells the RPC client (Silicium's Hub) and the GUI (RVM_UPDATED) that
     * an RVM has been written, provided it is the machine's RVM. The UUID
     * names the added snapshot or the added or removed screenshot.
     */
    void reportRVMChange(const retro::vault::RVMFile &rvm,
                             const string &kind, const utl::UUID &uuid = {});


    //
    // Handling workspaces
    //

public:

    /* Loads a workspace from a folder. The epilogue, if given, is a script
     * that runs on the loaded machine.
     */
    void loadWorkspace(const fs::path &path, const string &epilogue = "");

private:

    // Saves the workspace into an RVM and persists the manifest
    void hibernateWorkspace(retro::vault::RVMFile &rvm);

    /* Adds a snapshot to an RVM, persists the manifest, and informs the GUI
     * (SNAPSHOT_SAVED). This is the only way snapshots get into an RVM.
     * Returns the UUID of the new snapshot.
     */
    utl::UUID storeSnapshot(retro::vault::RVMFile &rvm, Compressor compressor);

    // Writes the workspace into a folder
    void writeWorkspace(const fs::path &path);

    // Replaces the workspace of an RVM and notes it in the manifest
    void updateWorkspace(retro::vault::RVMFile &rvm);

    /* Adds a snapshot, including a screenshot, to an RVM and notes it in
     * the manifest. The oldest snapshots are deleted beyond snapshotLimit.
     * Returns the UUID of the new snapshot.
     */
    utl::UUID updateSnapshot(retro::vault::RVMFile &rvm, Compressor compressor);

public:

    /* Components whose options are not part of a workspace. Workspace scripts
     * leave them out (see writeWorkspace), and loading a workspace leaves
     * them alone (see initWorkspace). The remote servers belong to the app
     * session rather than to a virtual machine.
     */
    inline static const std::vector<Class> workspaceExclusions = { Class::Host, Class::RemoteManager };

    // Checks whether an option is part of a workspace (see workspaceExclusions)
    bool isWorkspaceOption(Opt opt);

    // Called by (hidden) RetroShell 'workspace' commands
    void initWorkspace();
    void activateWorkspace();


    //
    // Handling snapshots
    //

public:

    // Takes a snapshot
    std::unique_ptr<Snapshot> takeSnapshot(Compressor compressor);

    /* Saves a snapshot into the machine's RVM after a delay (in seconds),
     * once or repeatedly (see processSNPEvent).
     */
    void scheduleSnapshot(Compressor compressor, isize delay, bool repeat);
    void cancelScheduledSnapshots();

    // Loads a snapshot from a file, or from the machine's RVM
    void loadSnapshot(const fs::path &path);
    void loadSnapshot(const Snapshot &file);
    void loadSnapshot(const utl::UUID &uuid);

    // Saves a snapshot to a file (without telling the GUI)
    void saveSnapshot(const fs::path &path, Compressor compressor);

    // Saves a snapshot into the machine's RVM (SNAPSHOT_SAVED)
    void saveSnapshot(Compressor compressor);

    // Deletes a snapshot from the machine's RVM
    void removeSnapshot(const utl::UUID &uuid);

    /* Gets or sets the number of snapshots an RVM keeps. A new limit takes
     * effect when the next snapshot is added.
     */
    isize getSnapshotLimit() const { return snapshotLimit; }
    void setSnapshotLimit(isize limit);

private:

    // Services a snapshot event (saves a scheduled snapshot)
    void processSNPEvent(EventID id);

    // Schedules the next snapshot event
    void scheduleNextSNPEvent();


    //
    // Handling screenshots
    //

public:

    /* Stores an encoded image (e.g., a PNG file) in the screenshots folder
     * of the machine's RVM and lists it in the manifest (see
     * RVMFile::addScreenshot). Returns the UUID of the new screenshot.
     */
    utl::UUID saveScreenshot(const u8 *data, isize size, const string &extension);

    // Deletes a screenshot from the machine's RVM
    void removeScreenshot(const utl::UUID &uuid);


    //
    // Handling Roms
    //

public:

    // Queries ROM information
    static RomTraits getRomTraits(u64 fnv);
    RomTraits getRomTraits(RomType type) const;

    // Computes a Rom checksum
    u32 romCRC32(RomType type) const;
    u64 romFNV64(RomType type) const;

    // Checks if a certain Rom is present
    bool hasRom(RomType type) const;
    bool hasMega65Rom(RomType type) const;

private:

    // Returns a revision string if a Mega65 Rom is installed
    const char *mega65BasicRev() const;
    const char *mega65KernalRev() const;

public:

    // Checks if the provided path references a Rom file
    optional<RomType> romType(const fs::path &path);
    
    // Installs a Rom
    void loadRom(const fs::path &path);
    void loadRom(const fs::path &path, RomType type);
    void loadRom(const RomFile &file);

    /* Installs a Rom by checksum. The Rom is searched in the roms folder of
     * the current search path (the workspace, when a workspace is loaded),
     * then among the Roms the Rom manager has located on disk. Throws
     * ROM_NOT_FOUND if neither has it.
     */
    void loadRomCRC32(u32 crc);

    // Returns the file holding the Rom with the given checksum (see loadRomCRC32)
    fs::path locateRom(u32 crc) const;

    // Returns the name a Rom is stored under in a workspace ("roms/<crc32>.rom")
    static fs::path romFileName(u32 crc);

    // Erases an installed Rom or all Roms
    void deleteRom(RomType type);
    void deleteRoms();

    // Saves a Rom to disk
    void saveRom(RomType rom, const fs::path &path);

    // Installs an OpenROM or all three of them
    void installOpenRom(RomType type);
    void installOpenRoms();

    
    //
    // Flashing files
    //

    // Flashes a single file into memory
    void flash(const fs::path &path, isize item = 0);
    void flashNew(const AnyFile &file);
    void flashNew(const AnyFile &file, isize item);
    void flash(const FileSystem &fs, isize item);


    //
    // Handling alarms
    //

public:

    /* Alarms are scheduled notifications set by the client (GUI). Once the
     * trigger cycle of an alarm has been reached, the emulator sends a
     * MSG_ALARM to the client.
     */
    void setAlarmAbs(Cycle trigger, i64 payload);
    void setAlarmRel(Cycle trigger, i64 payload);

    // Services an alarm event
    void processAlarmEvent();

private:

    // Schedules the next alarm event
    void scheduleNextAlarm();


    //
    // Miscellaneous
    //

public:

    // Translates the current clock cycle into pseudo-random number
    u32 random();

    // Translates seed into a pseudo-random number
    u32 random(u32 seed);
};

}
