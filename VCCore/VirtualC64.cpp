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

#include "vcconfig.h"
#include "VirtualC64.h"
#include "Emulator.h"
#include "RVMFile.h"

namespace vc64 {

DefaultsAPI VirtualC64::defaults(&Emulator::defaults);

/* All main API functions are annotated with one of the following keywords:
 *
 *   VC64_PUBLIC:
 *
 *     This macro performs a sanity check in debug builds by assuring
 *     that the function is called from outside the emulator thread.
 *
 *   VC64_PUBLIC_SUSPEND:
 *
 *     The macro additionally ensures that the emulator is in suspended
 *     state before the function body is executed. The emulator can suspend
 *     only after the current frame has been completed. Thus, calling
 *     an API function with this annotation may cause a noticable lag.
 */

struct SuspendResume {
    const API *api;
    SuspendResume(const API *api) : api(api) {
        assert(!api->emu || api->emu->isUserThread());
        api->suspend();
    }
    ~SuspendResume() { api->resume(); }
};

#define VC64_PUBLIC assert(!emu || emu->isUserThread());
#define VC64_PUBLIC_SUSPEND VC64_PUBLIC SuspendResume _sr(this);

void 
API::suspend() const
{
    VC64_PUBLIC
    emu->suspend();
}

void 
API::resume() const
{
    VC64_PUBLIC
    emu->resume();
}

string
VirtualC64::version()
{
    return C64::version();
}

string
VirtualC64::snapshotVersion()
{
    return C64::snapshotVersion();
}

string
VirtualC64::build()
{
    return C64::build();
}

VirtualC64::VirtualC64() {

    emu = new Emulator();

    // Wire all APIs...
    
    c64.emu = emu;
    c64.c64 = &emu->main;

    mem.emu = emu;
    mem.mem = &emu->main.mem;
    mem.debugger.emu = emu;
    mem.debugger.mem = &emu->main.mem;

    cpu.emu = emu;
    cpu.cpu = &emu->main.cpu;
    cpu.debugger.emu = emu;
    cpu.debugger.cpu = &emu->main.cpu;
    cpu.breakpoints.emu = emu;
    cpu.breakpoints.cpu = &emu->main.cpu;
    cpu.watchpoints.emu = emu;
    cpu.watchpoints.cpu = &emu->main.cpu;
    cpu.breakpoints.type = GuardType::BREAKPOINT;
    cpu.watchpoints.type = GuardType::WATCHPOINT;

    cia1.emu = emu;
    cia1.cia = &emu->main.cia1;

    cia2.emu = emu;
    cia2.cia = &emu->main.cia2;

    vicii.emu = emu;
    vicii.vicii = &emu->main.vic;

    sid.emu = emu;
    sid.sidBridge = &emu->main.sidBridge;

    audioPort.emu = emu;
    audioPort.audioPort = &emu->main.audioPort;

    videoPort.emu = emu;
    videoPort.videoPort = &emu->main.videoPort;

    shaderSettings.emu = emu;
    shaderSettings.shaderSettings = &emu->main.shaderSettings;

    xray.emu = emu;
    xray.xray = &emu->main.vic.xray;

    logicAnalyzer.emu = emu;
    logicAnalyzer.logicAnalyzer = &emu->main.logicAnalyzer;
    logicAnalyzer.beamtraps.emu = emu;
    logicAnalyzer.beamtraps.beamTraps = &emu->main.beamTraps;
    logicAnalyzer.beamtraps.type = GuardType::BEAMTRAP;

    keyboard.emu =emu;
    keyboard.keyboard = &emu->main.keyboard;

    datasette.emu = emu;
    datasette.datasette = &emu->main.datasette;

    controlPort1.emu = emu;
    controlPort1.controlPort = &emu->main.port1;
    controlPort1.mouse.emu = emu;
    controlPort1.mouse.mouse = &emu->main.port1.mouse;
    controlPort1.joystick.emu = emu;
    controlPort1.joystick.joystick = &emu->main.port1.joystick;
    controlPort1.paddle.emu = emu;
    controlPort1.paddle.paddle = &emu->main.port1.paddle;

    controlPort2.emu = emu;
    controlPort2.controlPort = &emu->main.port2;
    controlPort2.mouse.emu = emu;
    controlPort2.mouse.mouse = &emu->main.port2.mouse;
    controlPort2.joystick.emu = emu;
    controlPort2.joystick.joystick = &emu->main.port2.joystick;
    controlPort2.paddle.emu = emu;
    controlPort2.paddle.paddle = &emu->main.port2.paddle;

    userPort.emu = emu;
    userPort.userPort = &emu->main.userPort;
    userPort.rs232.emu = emu;
    userPort.rs232.rs232 = &emu->main.userPort.rs232;

    expansionPort.emu = emu;
    expansionPort.expansionPort = &emu->main.expansionport;

    serialPort.emu = emu;
    serialPort.serialPort = &emu->main.iec;

    drive8.emu = emu;
    drive8.drive = &emu->main.drive8;
    drive8.disk.drive = &emu->main.drive8;

    drive9.emu = emu;
    drive9.drive = &emu->main.drive9;
    drive9.disk.drive = &emu->main.drive9;

    remoteManager.emu = emu;
    remoteManager.remoteManager = &emu->main.remoteManager;

    retroShell.emu = emu;
    retroShell.retroShell = &emu->main.retroShell;

    defaults.emu = emu;
    defaults.defaults = &emu->defaults;
}

VirtualC64::~VirtualC64()
{
    VC64_PUBLIC

    // A suspended emulator thread cannot be halted, so give up forgotten suspensions
    while (emu->isSuspendedByCurrentThread()) emu->resume();

    halt();
    delete emu;
}

const EmulatorInfo &
VirtualC64::getInfo() const 
{
    VC64_PUBLIC
    return emu->info.current();
}

const EmulatorInfo &
VirtualC64::getCachedInfo() const
{
    VC64_PUBLIC
    return emu->info.backed();
}

const EmulatorMetrics &
VirtualC64::getMetrics() const
{
    VC64_PUBLIC
    return emu->metrics.current();
}

const EmulatorMetrics &
VirtualC64::getCachedMetrics() const
{
    VC64_PUBLIC
    return emu->metrics.backed();
}

bool
VirtualC64::isPoweredOn() const
{
    VC64_PUBLIC
    return emu->isPoweredOn();
}

bool
VirtualC64::isPoweredOff() const
{
    VC64_PUBLIC
    return emu->isPoweredOff();
}

bool
VirtualC64::isPaused() const
{
    VC64_PUBLIC
    return emu->isPaused();
}

bool
VirtualC64::isRunning() const
{
    VC64_PUBLIC
    return emu->isRunning();
}

bool
VirtualC64::isSuspended() const
{
    VC64_PUBLIC
    return emu->isSuspended();
}

bool
VirtualC64::isHalted() const
{
    VC64_PUBLIC
    return emu->isHalted();
}

bool
VirtualC64::isWarping() const
{
    VC64_PUBLIC
    return emu->isWarping();
}

bool
VirtualC64::isTracking() const
{
    VC64_PUBLIC
    return emu->isTracking();
}

void 
VirtualC64::checkReady() const
{
    VC64_PUBLIC
    emu->checkReady();
}

void
VirtualC64::powerOn()
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::POWER_ON));
}

void 
VirtualC64::powerOnAsync() 
{
    VC64_PUBLIC
    emu->put(Cmd::POWER_ON);
}

void
VirtualC64::powerOff()
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::POWER_OFF));
}

void 
VirtualC64::powerOffAsync() 
{
    VC64_PUBLIC
    emu->put(Cmd::POWER_OFF);
}

void
VirtualC64::run()
{
    VC64_PUBLIC
    
    // Throw an exception if the emulator is not ready to run
    checkReady();
    
    emu->sendAndWait(Command(Cmd::RUN));
}

void 
VirtualC64::runAsync() 
{
    VC64_PUBLIC
    
    // Throw an exception if the emulator is not ready to run
    checkReady();
    
    emu->put(Cmd::RUN);
}

void
VirtualC64::pause()
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::PAUSE));
}

void 
VirtualC64::pauseAsync() 
{
    VC64_PUBLIC

    emu->put(Cmd::PAUSE);
}

void
VirtualC64::hardReset()
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::HARD_RESET));
}

void
VirtualC64::hardResetAsync()
{
    VC64_PUBLIC
    emu->put(Cmd::HARD_RESET);
}

void
VirtualC64::softReset()
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::SOFT_RESET));
}

void
VirtualC64::softResetAsync()
{
    VC64_PUBLIC
    emu->put(Cmd::SOFT_RESET);
}

void
VirtualC64::halt()
{
    VC64_PUBLIC

    // Nothing to do without a running emulator thread
    if (!emu->isLaunched()) return;

    // A suspended thread cannot process the halt command, so waiting for it would never end
    if (emu->isSuspendedByCurrentThread()) throw CoreError(CoreError::NOT_LAUNCHED, "The emulator thread is suspended by the calling thread.");

    // Signal the emulator to halt
    emu->put(Cmd::HALT);
    
    // Wait for the thread to terminate
    emu->join();
}

void
VirtualC64::warpOn(isize source)
{
    VC64_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::WARP_ON, source));
}

void
VirtualC64::warpOnAsync(isize source)
{
    VC64_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->put(Cmd::WARP_ON, source);
}

void
VirtualC64::warpOff(isize source)
{
    VC64_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::WARP_OFF, source));
}

void 
VirtualC64::warpOffAsync(isize source)
{
    VC64_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->put(Cmd::WARP_OFF, source);
}

void
VirtualC64::trackOn(isize source)
{
    VC64_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::TRACK_ON, source));
}

void 
VirtualC64::trackOnAsync(isize source)
{
    VC64_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->put(Cmd::TRACK_ON, source);
}

void
VirtualC64::trackOff(isize source)
{
    VC64_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->sendAndWait(Command(Cmd::TRACK_OFF, source));
}

void 
VirtualC64::trackOffAsync(isize source)
{
    VC64_PUBLIC
    if (source < 0 || source > 6) throw CoreError(CoreError::OPT_INV_ARG, "0...6");
    emu->put(Cmd::TRACK_OFF, source);
}

void
VirtualC64::stepInto()
{
    VC64_PUBLIC
    checkReady();
    emu->sendAndWait(Command(Cmd::STEP_INTO));
}

void
VirtualC64::stepOver()
{
    VC64_PUBLIC
    checkReady();
    emu->sendAndWait(Command(Cmd::STEP_OVER));
}

void
VirtualC64::stepCycle()
{
    VC64_PUBLIC
    checkReady();
    emu->sendAndWait(Command(Cmd::STEP_CYCLE));
}

void
VirtualC64::finishLine()
{
    VC64_PUBLIC
    checkReady();
    emu->sendAndWait(Command(Cmd::FINISH_LINE));
}

void
VirtualC64::finishFrame()
{
    VC64_PUBLIC
    checkReady();
    emu->sendAndWait(Command(Cmd::FINISH_FRAME));
}

void
VirtualC64::wakeUp()
{
    VC64_PUBLIC
    emu->wakeUp();
}

void
VirtualC64::launch(const void *listener, Callback *func)
{
    VC64_PUBLIC
    emu->launch(listener, func);
}

void
VirtualC64::removeListener()
{
    VC64_PUBLIC
    emu->main.msgQueue.setListener(nullptr, nullptr);
}

bool
VirtualC64::isLaunched() const
{
    VC64_PUBLIC
    return emu->isLaunched();
}

i64
VirtualC64::get(Opt opt) const
{
    VC64_PUBLIC
    return emu->get(opt);
}

i64
VirtualC64::get(Opt opt, isize id) const
{
    VC64_PUBLIC
    return emu->get(opt, id);
}

void
VirtualC64::setAsync(ModelPreset model)
{
    VC64_PUBLIC
    putAsync(Cmd::CONFIG_MODEL, (i64)model);
}

void
VirtualC64::setAsync(MonitorPreset monitor)
{
    VC64_PUBLIC
    putAsync(Cmd::CONFIG_MONITOR, (i64)monitor);
}

void
VirtualC64::setAsync(ProfilePreset profile)
{
    VC64_PUBLIC
    putAsync(Cmd::CONFIG_PROFILE, (i64)profile);
}

void
VirtualC64::setAsync(Opt opt, i64 value)
{
    VC64_PUBLIC
    putAsync(Cmd::CONFIG_ALL, ConfigCmd { .option = opt, .value = value });
}

void
VirtualC64::set(ModelPreset model)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::CONFIG_MODEL, (i64)model));
}

void
VirtualC64::set(MonitorPreset monitor)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::CONFIG_MONITOR, (i64)monitor));
}

void
VirtualC64::set(ProfilePreset profile)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::CONFIG_PROFILE, (i64)profile));
}

OptionList
VirtualC64::presetOptions(ModelPreset model)
{
    return C64::presetOptions(model);
}

OptionList
VirtualC64::presetOptions(MonitorPreset monitor)
{
    return C64::presetOptions(monitor);
}

OptionList
VirtualC64::presetOptions(ProfilePreset profile)
{
    return C64::presetOptions(profile);
}

void
VirtualC64::set(Opt opt, i64 value)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::CONFIG_ALL, ConfigCmd { .option = opt, .value = value }));
}

void
VirtualC64::set(Opt opt, i64 value, isize id)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::CONFIG, ConfigCmd { .option = opt, .value = value, .id = id }));
}

void
VirtualC64::check(Opt opt, i64 value)
{
    VC64_PUBLIC
    emu->check(opt, value);
}

void
VirtualC64::check(Opt opt, i64 value, isize id)
{
    VC64_PUBLIC
    emu->check(opt, value, { id });
}

void
VirtualC64::setAsync(Opt opt, i64 value, isize id)
{
    VC64_PUBLIC
    putAsync(Cmd::CONFIG, ConfigCmd { .option = opt, .value = value, .id = id });
}

void
VirtualC64::sync()
{
    VC64_PUBLIC

    // A command that does nothing: once it has been carried out, so has everything before it
    emu->sendAndWait(Command(Cmd::NONE));
}

void
VirtualC64::exportConfig(const fs::path &path, bool diff) const
{
    VC64_PUBLIC_SUSPEND
    emu->main.exportConfig(path, diff);
}

void
VirtualC64::exportConfig(std::ostream &stream, bool diff) const
{
    VC64_PUBLIC_SUSPEND
    emu->main.exportConfig(stream, diff);
}

void
VirtualC64::call(const std::function<void()> &fn)
{
    VC64_PUBLIC
    emu->call(fn);
}

void
VirtualC64::callAsync(std::function<void()> fn, std::function<void(std::exception_ptr)> done)
{
    VC64_PUBLIC
    emu->callAsync(std::move(fn), std::move(done));
}

void
VirtualC64::put(const Command &cmd, const std::string &str)
{
    VC64_PUBLIC
    emu->sendAndWait(cmd, str);
}

void
VirtualC64::putAsync(const Command &cmd, const std::string &str)
{
    VC64_PUBLIC
    emu->put(cmd, str);
}


//
// C64API
//

u64
C64API::getAutoInspectionMask() const
{
    VC64_PUBLIC
    return c64->getAutoInspectionMask();
}

void
C64API::setAutoInspectionMask(u64 mask)
{
    VC64_PUBLIC
    emu->call([&]{
        c64->setAutoInspectionMask(mask);
    });
}

void
C64API::setAutoInspectionMaskAsync(u64 mask)
{
    VC64_PUBLIC
    emu->put(Cmd::INSPECTION_TARGET, i64(mask));
}

const C64Config &
C64API::getConfig() const
{
    VC64_PUBLIC
    return c64->getConfig();
}

const C64Info &
C64API::getInfo() const
{
    VC64_PUBLIC
    return c64->info.current();
}

const C64Info &
C64API::getCachedInfo() const
{
    VC64_PUBLIC
    return c64->info.backed();
}

void
C64API::dump(Category category, std::ostream &os) const
{
    VC64_PUBLIC_SUSPEND
    c64->dump(category, os);
}

bool
C64API::getMsg(Message &msg, std::exception_ptr &exception)
{
    VC64_PUBLIC
    return c64->msgQueue.get(msg, exception);
}

RomTraits
C64API::getRomTraits(RomType type) const
{
    VC64_PUBLIC
    return c64->getRomTraits(type);
}

bool
C64API::isWorkspaceOption(Opt opt) const
{
    VC64_PUBLIC

    // Which component owns an option never changes. No need to sync.
    return c64->isWorkspaceOption(opt);
}

std::optional<RVMInfo>
C64API::getRVMInfo() const
{
    VC64_PUBLIC
    std::optional<RVMInfo> result;
    emu->call([&]{
        if (auto *rvm = c64->getRVM()) result = RVMInfo { rvm->root(), rvm->getManifest() };
    });
    return result;
}

void
C64API::loadVm(const fs::path &path, const utl::UUID &snapshot)
{
    VC64_PUBLIC
    emu->call([&]{ c64->loadVm(path, snapshot); });
}

void
C64API::saveVm() const
{
    VC64_PUBLIC_SUSPEND
    c64->saveVm();
}

void
C64API::saveVmAsync() const
{
    VC64_PUBLIC
    emu->callAsync([this]{
        try { c64->saveVm(); } catch (...) {
            c64->msgQueue.put(Msg::HIBERNATED, std::current_exception());
        }
    });
}

void
C64API::saveVmAs(const fs::path &path) const
{
    VC64_PUBLIC_SUSPEND
    c64->saveVmAs(path);
}

void
C64API::saveVmAsAsync(const fs::path &path) const
{
    VC64_PUBLIC
    emu->callAsync([this, path]{
        try { c64->saveVmAs(path); } catch (...) {
            c64->msgQueue.put(Msg::HIBERNATED, std::current_exception());
        }
    });
}

void
C64API::hibernate(bool workspace, bool snapshot) const
{
    VC64_PUBLIC_SUSPEND
    c64->hibernate(workspace, snapshot);
}

void
C64API::hibernateAsync(bool workspace, bool snapshot) const
{
    VC64_PUBLIC
    emu->callAsync([this, workspace, snapshot]{
        try { c64->hibernate(workspace, snapshot); } catch (...) {
            c64->msgQueue.put(Msg::HIBERNATED, std::current_exception());
        }
    });
}

void
C64API::loadWorkspace(const fs::path &path)
{
    VC64_PUBLIC
    emu->call([&]{
        c64->loadWorkspace(path);
    });
}

std::unique_ptr<Snapshot>
C64API::takeSnapshot(Compressor compressor)
{
    VC64_PUBLIC

    std::unique_ptr<Snapshot> result;
    emu->call([&]{ result = c64->takeSnapshot(compressor); });
    return result;
}

void
C64API::scheduleSnapshot(Compressor compressor, isize delay, bool repeat)
{
    VC64_PUBLIC
    emu->call([&]{ c64->scheduleSnapshot(compressor, delay, repeat); });
}

void
C64API::cancelScheduledSnapshots()
{
    VC64_PUBLIC
    emu->call([&]{ c64->cancelScheduledSnapshots(); });
}

void
C64API::loadSnapshot(const Snapshot &snapshot)
{
    VC64_PUBLIC
    emu->call([&]{ c64->loadSnapshot(snapshot); });
}

void
C64API::loadSnapshot(const fs::path &path)
{
    VC64_PUBLIC
    emu->call([&]{
        c64->loadSnapshot(path);
    });
}

void
C64API::loadSnapshotAsync(const fs::path &path)
{
    VC64_PUBLIC
    emu->callAsync([this, path]{ c64->loadSnapshot(path); });
}

void
C64API::loadSnapshotAsync(const utl::UUID &uuid)
{
    VC64_PUBLIC
    emu->callAsync([this, uuid]{ c64->loadSnapshot(uuid); });
}

void
C64API::saveSnapshot(const fs::path &path, Compressor compressor) const
{
    VC64_PUBLIC_SUSPEND
    c64->saveSnapshot(path, compressor);
}

void
C64API::saveSnapshotAsync(Compressor compressor) const
{
    VC64_PUBLIC
    emu->callAsync([this, compressor]{
        try { c64->saveSnapshot(compressor); } catch (...) {
            c64->msgQueue.put(Msg::SNAPSHOT_SAVED, std::current_exception());
        }
    });
}

void
C64API::removeSnapshot(const utl::UUID &uuid)
{
    VC64_PUBLIC
    emu->call([&]{ c64->removeSnapshot(uuid); });
}

isize
C64API::defaultSnapshotLimit()
{
    return C64::defaultSnapshotLimit;
}

isize
C64API::getSnapshotLimit() const
{
    VC64_PUBLIC
    isize result = 0;
    emu->call([&]{ result = c64->getSnapshotLimit(); });
    return result;
}

void
C64API::setSnapshotLimit(isize limit)
{
    VC64_PUBLIC
    emu->call([&]{ c64->setSnapshotLimit(limit); });
}

utl::UUID
C64API::saveScreenshot(const u8 *data, isize size, const string &extension)
{
    VC64_PUBLIC
    utl::UUID result;
    emu->call([&]{ result = c64->saveScreenshot(data, size, extension); });
    return result;
}

void
C64API::removeScreenshot(const utl::UUID &uuid)
{
    VC64_PUBLIC
    emu->call([&]{ c64->removeScreenshot(uuid); });
}

void
C64API::loadRomAsync(const fs::path &path)
{
    VC64_PUBLIC
    emu->callAsync([this, path]{ c64->loadRom(path); });
}

void
C64API::loadRomAsync(const fs::path &path, RomType rom)
{
    VC64_PUBLIC
    emu->callAsync([this, path, rom]{ c64->loadRom(path, rom); });
}

void
C64API::loadRom(const fs::path &path)
{
    VC64_PUBLIC
    emu->call([&]{
        c64->loadRom(path);
    });
}

void
C64API::loadRom(const std::filesystem::path &path, RomType rom)
{
    VC64_PUBLIC
    emu->call([&]{
        c64->loadRom(path, rom);
    });
}

void 
C64API::deleteRom(RomType type)
{
    VC64_PUBLIC
    emu->call([&]{
        c64->deleteRom(type);
    });
}

void 
C64API::deleteRoms()
{
    VC64_PUBLIC
    emu->call([&]{
        c64->deleteRoms();
    });
}

void
C64API::saveRom(const std::filesystem::path &path, RomType rom)
{
    VC64_PUBLIC_SUSPEND
    c64->saveRom(rom, path);
}

void
C64API::installOpenRom(RomType type)
{
    VC64_PUBLIC
    emu->call([&]{
        c64->installOpenRom(type);
    });
}

void
C64API::installOpenRoms()
{
    VC64_PUBLIC
    emu->call([&]{
        c64->installOpenRoms();
    });
}

void
C64API::flash(const fs::path &path, isize item)
{
    VC64_PUBLIC
    emu->call([&]{
        c64->flash(path, item);
    });
}

void
C64API::flashAsync(const fs::path &path, isize item)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::FLASH, i64(item)), path.string());
}


//
// CPU
//

const CPUConfig &
CPUAPI::getConfig() const
{
    VC64_PUBLIC
    return cpu->getConfig();
}

const CPUInfo &
CPUAPI::getInfo() const
{
    VC64_PUBLIC
    return cpu->info.current();
}

const CPUInfo &
CPUAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return cpu->info.backed();
}

//
// CPU debugger
//

isize
CPUDebuggerAPI::loggedInstructions() const
{
    VC64_PUBLIC
    return cpu->debugger.loggedInstructions();
}

void
CPUDebuggerAPI::clearLog()
{
    VC64_PUBLIC
    emu->call([&]{
        cpu->debugger.clearLog();
    });
}

RecordedInstruction
CPUDebuggerAPI::logEntry(isize nr) const
{
    VC64_PUBLIC
    return cpu->debugger.logEntryAbs(nr);
}

void
CPUDebuggerAPI::setNumberFormat(DasmNumberFormat instrFormat, DasmNumberFormat dataFormat)
{
    VC64_PUBLIC
    emu->call([&]{
        auto style = cpu->getDasmStyle();
        style.instr = instrFormat;
        style.data = dataFormat;
        cpu->setDasmStyle(style);
    });
}

// Throws an exception if a disassembler format string is invalid
static void
checkDisassemblyFormat(const string &fmt)
{
    for (usize i = 0; i < fmt.size(); i++) {

        if (fmt[i] != '%') continue;

        while (++i < fmt.size() && isdigit(fmt[i])) { }

        if (i >= fmt.size()) throw CoreError(CoreError::OPT_INV_ARG, "A directive after %");
        if (!strchr("lpaxysbif", fmt[i])) throw CoreError(CoreError::OPT_INV_ARG, "l, p, a, x, y, s, b, i, or f after %");
    }
}

string
CPUDebuggerAPI::disassemble(u16 addr, const string &fmt, isize *len) const
{
    VC64_PUBLIC
    checkDisassemblyFormat(fmt);

    int length = 0;
    auto result = cpu->disassemble(fmt, addr, &length);
    if (len) *len = length;

    return result;
}

string
CPUDebuggerAPI::disassemble(u16 addr, const string &fmt, const DasmStyle &style, isize *len) const
{
    VC64_PUBLIC
    checkDisassemblyFormat(fmt);

    int length = 0;
    auto result = cpu->disassemble(fmt, addr, style, &length);
    if (len) *len = length;

    return result;
}

string
CPUDebuggerAPI::disassemble(u16 addr, const string &fmt, DasmNumbers numbers, isize *len) const
{
    return disassemble(addr, fmt, cpu->dasmStyle(numbers), len);
}

string
CPUDebuggerAPI::disassembleRecorded(isize nr, const string &fmt, const DasmStyle &style, isize *len) const
{
    VC64_PUBLIC
    checkDisassemblyFormat(fmt);

    int length = 0;
    auto result = cpu->debugger.disassembleRecorded(fmt, nr, style, &length);
    if (len) *len = length;

    return result;
}

string
CPUDebuggerAPI::disassembleRecorded(isize nr, const string &fmt, DasmNumbers numbers, isize *len) const
{
    return disassembleRecorded(nr, fmt, cpu->dasmStyle(numbers), len);
}

string
CPUDebuggerAPI::disassembleRecorded(isize nr, const string &fmt, isize *len) const
{
    VC64_PUBLIC
    checkDisassemblyFormat(fmt);

    int length = 0;
    auto result = cpu->debugger.disassembleRecorded(fmt, nr, &length);
    if (len) *len = length;

    return result;
}

//
// Guards
//

// Returns a copy of a guard, so that no pointer into the emulator leaves the API
static std::optional<GuardInfo>
guardInfo(const Guard *g)
{
    if (!g) return { };
    return GuardInfo { .addr = g->addr, .enabled = g->enabled, .ignore = g->ignore };
}

// Returns the guard list selected by the API
static const peddle::Guards &
guardList(const CPU *cpu, const BeamTraps *beamTraps, GuardType type)
{
    if (type == GuardType::BEAMTRAP) return beamTraps->getGuards();
    if (type == GuardType::WATCHPOINT) return cpu->debugger.watchpoints;
    return cpu->debugger.breakpoints;
}

isize
GuardsAPI::elements() const
{
    VC64_PUBLIC
    return guardList(cpu, beamTraps, type).elements();
}

std::optional<GuardInfo>
GuardsAPI::guardNr(isize nr) const
{
    VC64_PUBLIC
    return guardInfo(guardList(cpu, beamTraps, type).guardNr(nr));
}

std::optional<GuardInfo>
GuardsAPI::guardAt(u32 target) const
{
    VC64_PUBLIC
    return guardInfo(guardList(cpu, beamTraps, type).guardAt(target));
}

void
GuardsAPI::setAt(u32 target, isize ignores)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_SET_AT, GuardCmd { .list = type, .addr = target, .ignores = ignores }));
}

void
GuardsAPI::setAtAsync(u32 target, isize ignores)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_SET_AT, GuardCmd { .list = type, .addr = target, .ignores = ignores }));
}

void
GuardsAPI::moveTo(isize nr, u32 target)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_MOVE_NR, GuardCmd { .list = type, .nr = nr, .addr = target }));
}

void
GuardsAPI::moveToAsync(isize nr, u32 target)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_MOVE_NR, GuardCmd { .list = type, .nr = nr, .addr = target }));
}

void
GuardsAPI::remove(isize nr)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_REMOVE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::removeAsync(isize nr)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_REMOVE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::removeAt(u32 target)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_REMOVE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::removeAtAsync(u32 target)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_REMOVE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::removeAll()
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_REMOVE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::removeAllAsync()
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_REMOVE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::enable(isize nr)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_ENABLE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::enableAsync(isize nr)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_ENABLE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::enableAt(u32 target)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_ENABLE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::enableAtAsync(u32 target)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_ENABLE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::enableAll()
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_ENABLE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::enableAllAsync()
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_ENABLE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::disable(isize nr)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_DISABLE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::disableAsync(isize nr)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_DISABLE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::disableAt(u32 target)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_DISABLE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::disableAtAsync(u32 target)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_DISABLE_AT, GuardCmd { .list = type, .addr = target }));
}

void
GuardsAPI::disableAll()
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_DISABLE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::disableAllAsync()
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_DISABLE_ALL, GuardCmd { .list = type }));
}

void
GuardsAPI::toggle(isize nr)
{
    VC64_PUBLIC
    emu->sendAndWait(Command(Cmd::GUARD_TOGGLE_NR, GuardCmd { .list = type, .nr = nr }));
}

void
GuardsAPI::toggleAsync(isize nr)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::GUARD_TOGGLE_NR, GuardCmd { .list = type, .nr = nr }));
}


//
// Memory
//

const MemConfig &
MemoryAPI::getConfig() const
{
    VC64_PUBLIC
    return mem->getConfig();
}

const MemInfo &
MemoryAPI::getInfo() const
{
    VC64_PUBLIC
    return mem->info.current();
}

const MemInfo &
MemoryAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return mem->info.backed();
}

string
MemoryDebuggerAPI::ascDump(MemType src, u16 addr, isize bytes) const
{
    VC64_PUBLIC
    return mem->debugger.ascDump(src, addr, bytes);
}

string
MemoryDebuggerAPI::hexDump(MemType src, u16 addr, isize bytes, isize sz) const
{
    VC64_PUBLIC
    return mem->debugger.hexDump(src, addr, bytes, sz);
}

string
MemoryDebuggerAPI::decDump(MemType src, u16 addr, isize bytes, isize sz) const
{
    VC64_PUBLIC
    return mem->debugger.decDump(src, addr, bytes, sz);
}

string
MemoryDebuggerAPI::memDump(MemType src, u16 addr, isize bytes, isize sz) const
{
    VC64_PUBLIC
    return mem->debugger.memDump(src, addr, bytes, sz);
}


//
// CIAs
//

const CIAConfig &
CIAAPI::getConfig() const
{
    VC64_PUBLIC
    return cia->getConfig();
}

const CIAInfo &
CIAAPI::getInfo() const
{
    VC64_PUBLIC
    return cia->info.current();
}

const CIAInfo &
CIAAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return cia->info.backed();
}

const CIAMetrics &
CIAAPI::getMetrics() const
{
    VC64_PUBLIC
    return cia->metrics.current();
}

const CIAMetrics &
CIAAPI::getCachedMetrics() const
{
    VC64_PUBLIC
    return cia->metrics.backed();
}


//
// VICII
//

const VICIITraits &
VICIIAPI::getTraits() const
{
    VC64_PUBLIC
    return vicii->getTraits();
}

const VICIIConfig &
VICIIAPI::getConfig() const
{
    VC64_PUBLIC
    return vicii->getConfig();
}

const VICIIInfo &
VICIIAPI::getInfo() const
{
    VC64_PUBLIC
    return vicii->info.current();
}

const VICIIInfo &
VICIIAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return vicii->info.backed();
}

SpriteInfo
VICIIAPI::getSpriteInfo(isize nr) const
{
    VC64_PUBLIC
    return vicii->getSpriteInfo(nr);
}

u32
VICIIAPI::getColor(isize nr) const
{
    VC64_PUBLIC
    return vicii->getColor(nr);
}

u32
VICIIAPI::getColor(isize nr, Palette palette) const
{
    VC64_PUBLIC
    return vicii->getColor(nr, palette);
}


//
// SID
//

const SIDInfo &
SIDAPI::getInfo(isize nr) const
{
    VC64_PUBLIC
    if (nr < 0 || nr > 3) throw CoreError(CoreError::OPT_INV_ARG, "0...3");

    return sidBridge->sid[nr].info.current();
}

const SIDInfo &
SIDAPI::getCachedInfo(isize nr) const
{
    VC64_PUBLIC
    if (nr < 0 || nr > 3) throw CoreError(CoreError::OPT_INV_ARG, "0...3");

    return sidBridge->sid[nr].info.backed();
}

float
SIDAPI::draw(u32 *buffer, isize width, isize height,
                         float maxAmp, u32 color, isize sid) const
{
    VC64_PUBLIC
    return sidBridge->draw(buffer, width, height, maxAmp, color, sid);
}


//
// Audio port
//

const AudioPortMetrics &
AudioPortAPI::getMetrics() const
{
    VC64_PUBLIC
    return audioPort->metrics.current();
}

const AudioPortMetrics &
AudioPortAPI::getCachedMetrics() const
{
    VC64_PUBLIC
    return audioPort->metrics.backed();
}

const AudioPortConfig &
AudioPortAPI::getConfig() const
{
    VC64_PUBLIC
    return audioPort->getConfig();
}

const AudioPortInfo &
AudioPortAPI::getInfo() const
{
    VC64_PUBLIC
    return audioPort->info.current();
}

const AudioPortInfo &
AudioPortAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return audioPort->info.backed();
}


float
AudioPortAPI::drawL(u32 *buffer, isize width, isize height, float maxAmp, u32 color) const
{
    VC64_PUBLIC
    return audioPort->stream.drawL(buffer, width, height, maxAmp, color);
}

float
AudioPortAPI::drawR(u32 *buffer, isize width, isize height, float maxAmp, u32 color) const
{
    VC64_PUBLIC
    return audioPort->stream.drawR(buffer, width, height, maxAmp, color);
}

isize
AudioPortAPI::copyMono(float *buffer, isize n)
{
    VC64_PUBLIC
    return audioPort->copyMono(buffer, n);
}

isize
AudioPortAPI::copyStereo(float *left, float *right, isize n)
{
    VC64_PUBLIC
    return audioPort->copyStereo(left, right, n);
}

isize
AudioPortAPI::copyInterleaved(float *buffer, isize n)
{
    VC64_PUBLIC
    return audioPort->copyInterleaved(buffer, n);
}


//
// Video port
//

const VideoPortConfig &
VideoPortAPI::getConfig() const
{
    VC64_PUBLIC
    return videoPort->getConfig();
}

const VideoPortInfo &
VideoPortAPI::getInfo() const
{
    VC64_PUBLIC
    return videoPort->info.current();
}

const VideoPortInfo &
VideoPortAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return videoPort->info.backed();
}

void
VideoPortAPI::lockTexture()
{
    VC64_PUBLIC
    emu->lockTexture();
}

void
VideoPortAPI::unlockTexture()
{
    VC64_PUBLIC
    emu->unlockTexture();
}

const u32 *
VideoPortAPI::getTexture() const
{
    VC64_PUBLIC
    return (u32 *)emu->getTexture().pixels.ptr;
}

const u32 *
VideoPortAPI::getTexture(isize *nr) const
{
    VC64_PUBLIC
    auto &texture = emu->getTexture();

    *nr = isize(texture.nr);

    return (u32 *)texture.pixels.ptr;
}

const u32 *
VideoPortAPI::getXrayTexture() const
{
    VC64_PUBLIC
    return (u32 *)emu->getXrayTexture().pixels.ptr;
}

const u32 *
VideoPortAPI::getXrayTexture(isize *nr) const
{
    VC64_PUBLIC
    auto &texture = emu->getXrayTexture();

    *nr = isize(texture.nr);

    return (u32 *)texture.pixels.ptr;
}

void
VideoPortAPI::saveTexture(const fs::path &path) const
{
    VC64_PUBLIC
    emu->lockTexture();
    try { videoPort->saveTexture(path); }
    catch (...) { emu->unlockTexture(); throw; }
    emu->unlockTexture();
}

void
VideoPortAPI::saveTexture(const fs::path &path, isize x1, isize x2, isize y1, isize y2) const
{
    VC64_PUBLIC
    emu->lockTexture();
    try { videoPort->saveTexture(path, x1, x2, y1, y2); }
    catch (...) { emu->unlockTexture(); throw; }
    emu->unlockTexture();
}

void
VideoPortAPI::saveXrayTexture(const fs::path &path) const
{
    VC64_PUBLIC
    emu->lockTexture();
    try { videoPort->saveXrayTexture(path); }
    catch (...) { emu->unlockTexture(); throw; }
    emu->unlockTexture();
}

void
VideoPortAPI::saveXrayTexture(const fs::path &path, isize x1, isize x2, isize y1, isize y2) const
{
    VC64_PUBLIC
    emu->lockTexture();
    try { videoPort->saveXrayTexture(path, x1, x2, y1, y2); }
    catch (...) { emu->unlockTexture(); throw; }
    emu->unlockTexture();
}

std::vector<u8>
VideoPortAPI::encodeTexture() const
{
    VC64_PUBLIC
    emu->lockTexture();
    try { auto png = videoPort->encodeTexture(); emu->unlockTexture(); return png; }
    catch (...) { emu->unlockTexture(); throw; }
}

std::vector<u8>
VideoPortAPI::encodeTexture(isize x1, isize x2, isize y1, isize y2) const
{
    VC64_PUBLIC
    emu->lockTexture();
    try { auto png = videoPort->encodeTexture(x1, x2, y1, y2); emu->unlockTexture(); return png; }
    catch (...) { emu->unlockTexture(); throw; }
}

std::vector<u8>
VideoPortAPI::encodeXrayTexture() const
{
    VC64_PUBLIC
    emu->lockTexture();
    try { auto png = videoPort->encodeXrayTexture(); emu->unlockTexture(); return png; }
    catch (...) { emu->unlockTexture(); throw; }
}

std::vector<u8>
VideoPortAPI::encodeXrayTexture(isize x1, isize x2, isize y1, isize y2) const
{
    VC64_PUBLIC
    emu->lockTexture();
    try { auto png = videoPort->encodeXrayTexture(x1, x2, y1, y2); emu->unlockTexture(); return png; }
    catch (...) { emu->unlockTexture(); throw; }
}

void
VideoPortAPI::findInnerArea(isize &x1, isize &x2, isize &y1, isize &y2) const
{
    VC64_PUBLIC_SUSPEND
    videoPort->findInnerArea(x1, x2, y1, y2);
}

void
VideoPortAPI::findInnerAreaNormalized(double &x1, double &x2, double &y1, double &y2) const
{
    VC64_PUBLIC_SUSPEND
    videoPort->findInnerAreaNormalized(x1, x2, y1, y2);
}


//
// Shader settings
//

std::map<string, string>
ShaderSettingsAPI::get() const
{
    VC64_PUBLIC
    return shaderSettings->get();
}

void
ShaderSettingsAPI::set(const string &name, const string &value)
{
    VC64_PUBLIC
    shaderSettings->set(name, value);
}

void
ShaderSettingsAPI::set(const std::map<string, string> &values)
{
    VC64_PUBLIC
    shaderSettings->set(values);
}

void
ShaderSettingsAPI::reset(const string &name)
{
    VC64_PUBLIC
    shaderSettings->reset(name);
}

void
ShaderSettingsAPI::reset()
{
    VC64_PUBLIC
    shaderSettings->reset();
}


//
// DMA Debugger
//

const XRayConfig &
XRayAPI::getConfig() const
{
    VC64_PUBLIC
    return xray->getConfig();
}


//
// Logic Analyzer
//

const LogicAnalyzerConfig &
LogicAnalyzerAPI::getConfig() const
{
    VC64_PUBLIC
    return logicAnalyzer->getConfig();
}

std::vector<LogicAnalyzerSample>
LogicAnalyzerAPI::getTrace() const
{
    VC64_PUBLIC
    return logicAnalyzer->getTrace();
}

std::string
LogicAnalyzerAPI::symbolize(u16 addr, MemType type)
{
    return LogicAnalyzer::symbolize(addr, type);
}


//
// Keyboard
//

bool 
KeyboardAPI::isPressed(C64Key key) const
{
    VC64_PUBLIC
    return keyboard->isPressed(key);
}

void
KeyboardAPI::press(C64Key key, double delay, double duration)
{
    VC64_PUBLIC

    emu->put(Command(Cmd::KEY_PRESS, KeyCmd { .keycode = (u8)key.nr, .delay = delay }));

    if (duration != 0.0) {

        emu->put(Command(Cmd::KEY_RELEASE, KeyCmd { .keycode = (u8)key.nr, .delay = delay + duration }));
    }
}

void
KeyboardAPI::toggle(C64Key key, double delay, double duration)
{
    VC64_PUBLIC

    emu->put(Command(Cmd::KEY_TOGGLE, KeyCmd { .keycode = (u8)key.nr, .delay = delay }));

    if (duration != 0.0) {

        emu->put(Command(Cmd::KEY_TOGGLE, KeyCmd { .keycode = (u8)key.nr, .delay = delay + duration }));
    }
}

void
KeyboardAPI::release(C64Key key, double delay)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::KEY_RELEASE, KeyCmd { .keycode = (u8)key.nr, .delay = delay }));
}

void
KeyboardAPI::releaseAll(double delay)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::KEY_RELEASE_ALL, KeyCmd { .delay = delay }));
}

bool
KeyboardAPI::isLocked(C64Key key) const
{
    VC64_PUBLIC
    return keyboard->isLocked(key);
}

void
KeyboardAPI::lock(C64Key key, double delay)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::KEY_LOCK, KeyCmd { .keycode = (u8)key.nr, .delay = delay }));
}

void
KeyboardAPI::unlock(C64Key key, double delay)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::KEY_UNLOCK, KeyCmd { .keycode = (u8)key.nr, .delay = delay }));
}

void
KeyboardAPI::unlockAll(double delay)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::KEY_UNLOCK_ALL, KeyCmd { .delay = delay }));
}

void
KeyboardAPI::autoType(const string &text)
{
    VC64_PUBLIC
    emu->put(Cmd::KEY_AUTOTYPE, text);
}

void
KeyboardAPI::abortTyping()
{
    VC64_PUBLIC
    emu->put(Cmd::KEY_ABORT_TYPING);
}


//
// Joystick
//

const JoystickConfig &
JoystickAPI::getConfig() const
{
    VC64_PUBLIC
    return joystick->getConfig();
}

const JoystickInfo &
JoystickAPI::getInfo() const
{
    VC64_PUBLIC
    return joystick->info.current();
}

const JoystickInfo &
JoystickAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return joystick->info.backed();
}

void
JoystickAPI::trigger(GamePadAction event)
{
    VC64_PUBLIC
    emu->put(Cmd::JOY_EVENT, GamePadCmd { .port = joystick->objid, .action = event });
}

void
JoystickAPI::trigger(const std::array<bool, 5> &state, const std::array<bool, 5> &previous)
{
    VC64_PUBLIC

    u32 mask = 0;
    for (usize i = 0; i < 5; i++) {

        if (state[i]) mask |= 1u << i;
        if (previous[i]) mask |= 1u << (i + 8);
    }

    emu->put(Command(Cmd::JOY_STATE, JoyStateCmd { .port = joystick->objid, .state = mask }));
}


//
// Paddle
//

const PaddleInfo &
PaddleAPI::getInfo() const
{
    VC64_PUBLIC
    return paddle->info.current();
}

const PaddleInfo &
PaddleAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return paddle->info.backed();
}


//
// Datasette
//

const DatasetteInfo &
DatasetteAPI::getInfo() const
{
    VC64_PUBLIC
    return datasette->info.current();
}

const DatasetteInfo &
DatasetteAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return datasette->info.backed();
}

void
DatasetteAPI::insertTape(const fs::path &path)
{
    VC64_PUBLIC
    emu->call([&]{
        datasette->insertTape(path);
    });
}

void
DatasetteAPI::insertTapeAsync(const fs::path &path)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::DATASETTE_INSERT), path.string());
}

void
DatasetteAPI::ejectTape()
{
    VC64_PUBLIC
    emu->call([&]{
        datasette->ejectTape();
    });
}


void
DatasetteAPI::exportTape(const fs::path &path) const
{
    VC64_PUBLIC
    datasette->exportTAP(path);
}


//
// RS232
//

void
RS232API::operator<<(char c)
{
    VC64_PUBLIC
    *rs232 << c;
}

void 
RS232API::operator<<(const string &s)
{
    VC64_PUBLIC
    *rs232 << s;
}

std::u16string
RS232API::readIncoming()
{
    VC64_PUBLIC
    return rs232->readIncoming();
}

std::u16string 
RS232API::readOutgoing()
{
    VC64_PUBLIC
    return rs232->readOutgoing();
}

int
RS232API::readIncomingPrintableByte()
{
    VC64_PUBLIC
    return rs232->readIncomingPrintableByte();
}

int
RS232API::readOutgoingPrintableByte()
{
    VC64_PUBLIC
    return rs232->readOutgoingPrintableByte();
}


//
// Mouse
//

const MouseConfig &
MouseAPI::getConfig() const
{
    VC64_PUBLIC
    return mouse->getConfig();
}

void
MouseAPI::setXY(double x, double y)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::MOUSE_MOVE_ABS, CoordCmd { .port = mouse->objid, .x = x, .y = y }));
}

void
MouseAPI::setDxDy(double dx, double dy)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::MOUSE_MOVE_REL, CoordCmd { .port = mouse->objid, .x = dx, .y = dy }));
}

void
MouseAPI::trigger(GamePadAction action)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::MOUSE_BUTTON, GamePadCmd { .port = mouse->objid, .action = action }));
}


bool
MouseAPI::detectShakeXY(double x, double y)
{
    VC64_PUBLIC
    return mouse->detectShakeXY(x, y);
}

bool
MouseAPI::detectShakeDxDy(double dx, double dy)
{
    VC64_PUBLIC
    return mouse->detectShakeDxDy(dx, dy);
}


//
// RemoteManager
//

const RemoteManagerInfo &
RemoteManagerAPI::getInfo() const
{
    VC64_PUBLIC
    return remoteManager->info.current();
}

const RemoteManagerInfo &
RemoteManagerAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return remoteManager->info.backed();
}

void
RemoteManagerAPI::send(ServerType server, const string &payload)
{
    VC64_PUBLIC
    remoteManager->send(server, payload);
}


//
// RetroShell
//

const RetroShellInfo &
RetroShellAPI::getInfo() const
{
    VC64_PUBLIC
    return retroShell->info.current();
}

const RetroShellInfo &
RetroShellAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return retroShell->info.backed();
}

string
RetroShellAPI::text() const
{
    VC64_PUBLIC_SUSPEND
    return string(retroShell->text());
}

void
RetroShellAPI::press(RSKey key, bool shift)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::RSH_PRESS_KEY, i64(key), i64(shift)));
}

void
RetroShellAPI::press(char c)
{
    VC64_PUBLIC
    emu->put(Cmd::RSH_PRESS_CHAR, i64(c));
}

void
RetroShellAPI::press(const string &s)
{
    VC64_PUBLIC
    emu->put(Cmd::RSH_PRESS_TEXT, s);
}

isize
RetroShellAPI::execScriptAsync(const fs::path &path)
{
    VC64_PUBLIC
    return retroShell->asyncExecScript(path);
}

isize
RetroShellAPI::execScriptAsync(std::stringstream &ss)
{
    VC64_PUBLIC
    return retroShell->asyncExecScript(ss);
}

isize
RetroShellAPI::execScriptAsync(const std::ifstream &fs)
{
    VC64_PUBLIC
    return retroShell->asyncExecScript(fs);
}

isize
RetroShellAPI::execScriptAsync(const string &contents)
{
    VC64_PUBLIC
    return retroShell->asyncExecScript(contents);
}

void
RetroShellAPI::setStream(std::ostream &os)
{
    VC64_PUBLIC
    emu->call([&]{
        retroShell->setStream(os);
    });
}


//
// Expansion port
//

CartridgeTraits
ExpansionPortAPI::getCartridgeTraits() const
{
    VC64_PUBLIC
    return expansionPort->getCartridgeTraits();
}

const CartridgeInfo &
ExpansionPortAPI::getInfo() const
{
    VC64_PUBLIC
    return expansionPort->getInfo();
}

const CartridgeInfo &
ExpansionPortAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return expansionPort->getCachedInfo();
}

CartridgeRomInfo
ExpansionPortAPI::getRomInfo(isize nr) const
{
    VC64_PUBLIC
    return expansionPort->getRomInfo(nr);
}

void
ExpansionPortAPI::attachCartridge(const std::filesystem::path &path, bool reset)
{
    VC64_PUBLIC
    emu->call([&]{
        expansionPort->attachCartridge(path, reset);
    });
}

void
ExpansionPortAPI::attachCartridgeAsync(const std::filesystem::path &path, bool reset)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::CRT_ATTACH, i64(reset)), path.string());
}

void
ExpansionPortAPI::attachReu(isize capacity)
{
    VC64_PUBLIC
    emu->call([&]{
        expansionPort->attachReu(capacity);
    });
}

void
ExpansionPortAPI::attachGeoRam(isize capacity)
{
    VC64_PUBLIC
    emu->call([&]{
        expansionPort->attachGeoRam(capacity);
    });
}

void
ExpansionPortAPI::attachIsepicCartridge()
{
    VC64_PUBLIC
    emu->call([&]{
        expansionPort->attachIsepicCartridge();
    });
}

void
ExpansionPortAPI::detachCartridge()
{
    VC64_PUBLIC
    emu->call([&]{
        expansionPort->detachCartridge();
    });
}

void
ExpansionPortAPI::exportCRT(const fs::path &path) const
{
    VC64_PUBLIC
    expansionPort->exportCRT(path);
}


//
// Disk
//

FloppyDisk *
DiskAPI::get()
{
    VC64_PUBLIC
    return drive->disk.get();
}


//
// Drive
//

const DriveConfig &
DriveAPI::getConfig() const
{
    VC64_PUBLIC
    return drive->getConfig();
}

const DriveInfo &
DriveAPI::getInfo() const
{
    VC64_PUBLIC
    return drive->info.current();
}

const DriveInfo &
DriveAPI::getCachedInfo() const
{
    VC64_PUBLIC
    return drive->info.backed();
}

void
DriveAPI::insertBlankDisk(FSFormat fstype, string name, const fs::path &folder)
{
    VC64_PUBLIC
    emu->call([&]{
        drive->insertNewDisk(fstype, name, folder);
    });
}

void
DriveAPI::insert(const fs::path &path, bool wp)
{
    VC64_PUBLIC
    emu->call([&]{
        drive->insertDisk(path, wp);
    });
}

void
DriveAPI::insertAsync(const fs::path &path, bool wp)
{
    VC64_PUBLIC
    emu->put(Command(Cmd::DSK_INSERT, i64(drive->objid), i64(wp)), path.string());
}

void
DriveAPI::ejectDisk()
{
    VC64_PUBLIC
    emu->call([&]{
        drive->ejectDisk();
    });
}

void
DriveAPI::save(const std::filesystem::path& path)
{
    VC64_PUBLIC_SUSPEND
    drive->writeToFile(path);
}

void
DriveAPI::saveFiles(const std::filesystem::path& path)
{
    VC64_PUBLIC_SUSPEND
    drive->saveFiles(path);
}


//
// Defaults
//

void
DefaultsAPI::load(const fs::path &path)
{
    VC64_PUBLIC
    defaults->load(path);
}

void
DefaultsAPI::load(std::ifstream &stream)
{
    VC64_PUBLIC
    defaults->load(stream);
}

void
DefaultsAPI::load(std::stringstream &stream)
{
    VC64_PUBLIC
    defaults->load(stream);
}

void
DefaultsAPI::save(const fs::path &path)
{
    VC64_PUBLIC
    defaults->save(path);
}

void
DefaultsAPI::save(std::ofstream &stream)
{
    VC64_PUBLIC
    defaults->save(stream);
}

void
DefaultsAPI::save(std::stringstream &stream)
{
    VC64_PUBLIC
    defaults->save(stream);
}

string
DefaultsAPI::getRaw(const string &key) const
{
    VC64_PUBLIC
    return defaults->getRaw(key);
}

i64
DefaultsAPI::get(const string &key) const
{
    VC64_PUBLIC
    return defaults->get(key);
}

i64
DefaultsAPI::get(Opt opt, isize nr) const
{
    VC64_PUBLIC
    return defaults->get(opt, nr);
}

string
DefaultsAPI::getFallbackRaw(const string &key) const
{
    VC64_PUBLIC
    return defaults->getFallbackRaw(key);
}

i64
DefaultsAPI::getFallback(const string &key) const
{
    VC64_PUBLIC
    return defaults->getFallback(key);
}

i64
DefaultsAPI::getFallback(Opt opt, isize nr) const
{
    VC64_PUBLIC
    return defaults->getFallback(opt, nr);
}

void
DefaultsAPI::set(const string &key, const string &value)
{
    VC64_PUBLIC
    defaults->set(key, value);
}

void
DefaultsAPI::set(Opt opt, const string &value)
{
    VC64_PUBLIC
    defaults->set(opt, value);
}

void
DefaultsAPI::set(Opt opt, const string &value, std::vector<isize> objids)
{
    VC64_PUBLIC
    defaults->set(opt, value, objids);
}

void
DefaultsAPI::set(Opt opt, i64 value)
{
    VC64_PUBLIC
    defaults->set(opt, value);
}

void
DefaultsAPI::set(Opt opt, i64 value, std::vector<isize> objids)
{
    VC64_PUBLIC
    defaults->set(opt, value, objids);
}

void
DefaultsAPI::setFallback(const string &key, const string &value)
{
    VC64_PUBLIC
    defaults->setFallback(key, value);
}

void
DefaultsAPI::setFallback(Opt opt, const string &value)
{
    VC64_PUBLIC
    defaults->setFallback(opt, value);
}

void
DefaultsAPI::setFallback(Opt opt, const string &value, std::vector<isize> objids)
{
    VC64_PUBLIC
    defaults->setFallback(opt, value, objids);
}

void
DefaultsAPI::setFallback(Opt opt, i64 value)
{
    VC64_PUBLIC
    defaults->setFallback(opt, value);
}

void
DefaultsAPI::setFallback(Opt opt, i64 value, std::vector<isize> objids)
{
    VC64_PUBLIC
    defaults->setFallback(opt, value, objids);
}

void
DefaultsAPI::remove()
{
    VC64_PUBLIC
    defaults->remove();
}

void
DefaultsAPI::remove(const string &key)
{
    VC64_PUBLIC
    defaults->remove(key);
}

void
DefaultsAPI::remove(Opt opt)
{
    VC64_PUBLIC
    defaults->remove(opt);
}

void
DefaultsAPI::remove(Opt opt, std::vector <isize> objids)
{
    VC64_PUBLIC
    defaults->remove(opt, objids);
}


//
// Danger zone: raw access to the components
//

Emulator &
VirtualC64::getEmulator()
{
    return *emu;
}

C64 &
VirtualC64::getC64()
{
    return *c64.c64;
}

Memory &
VirtualC64::getMemory()
{
    return *mem.mem;
}

CPU &
VirtualC64::getCPU()
{
    return *cpu.cpu;
}

VICII &
VirtualC64::getVICII()
{
    return *vicii.vicii;
}

SIDBridge &
VirtualC64::getSID()
{
    return *sid.sidBridge;
}

AudioPort &
VirtualC64::getAudioPort()
{
    return *audioPort.audioPort;
}

VideoPort &
VirtualC64::getVideoPort()
{
    return *videoPort.videoPort;
}

XRay &
VirtualC64::getXRay()
{
    return *xray.xray;
}

Keyboard &
VirtualC64::getKeyboard()
{
    return *keyboard.keyboard;
}

Datasette &
VirtualC64::getDatasette()
{
    return *datasette.datasette;
}

UserPort &
VirtualC64::getUserPort()
{
    return *userPort.userPort;
}

RS232 &
VirtualC64::getRS232()
{
    return *userPort.rs232.rs232;
}

ExpansionPort &
VirtualC64::getExpansionPort()
{
    return *expansionPort.expansionPort;
}

SerialPort &
VirtualC64::getSerialPort()
{
    return *serialPort.serialPort;
}

RemoteManager &
VirtualC64::getRemoteManager()
{
    return *remoteManager.remoteManager;
}

RetroShell &
VirtualC64::getRetroShell()
{
    return *retroShell.retroShell;
}

Defaults &
VirtualC64::getDefaults()
{
    return *defaults.defaults;
}

CIA &
VirtualC64::getCIA(isize nr)
{
    if (nr < 0 || nr > 1) throw CoreError(CoreError::OPT_INV_ARG, "0...1");

    return nr == 0 ? *cia1.cia : *cia2.cia;
}

ControlPort &
VirtualC64::getControlPort(isize nr)
{
    if (nr < 0 || nr > 1) throw CoreError(CoreError::OPT_INV_ARG, "0...1");

    return nr == 0 ? *controlPort1.controlPort : *controlPort2.controlPort;
}

Mouse &
VirtualC64::getMouse(isize port)
{
    if (port < 0 || port > 1) throw CoreError(CoreError::OPT_INV_ARG, "0...1");

    return port == 0 ? *controlPort1.mouse.mouse : *controlPort2.mouse.mouse;
}

Joystick &
VirtualC64::getJoystick(isize port)
{
    if (port < 0 || port > 1) throw CoreError(CoreError::OPT_INV_ARG, "0...1");

    return port == 0 ? *controlPort1.joystick.joystick : *controlPort2.joystick.joystick;
}

Paddle &
VirtualC64::getPaddle(isize port)
{
    if (port < 0 || port > 1) throw CoreError(CoreError::OPT_INV_ARG, "0...1");

    return port == 0 ? *controlPort1.paddle.paddle : *controlPort2.paddle.paddle;
}

Drive &
VirtualC64::getDrive(isize nr)
{
    if (nr < 0 || nr > 1) throw CoreError(CoreError::OPT_INV_ARG, "0...1");

    return nr == 0 ? *drive8.drive : *drive9.drive;
}

}
