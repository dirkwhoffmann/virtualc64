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
#include "Emulator.h"
#include "CoreError.h"
#include "MediaError.h"
#include "Option.h"

namespace vc64 {

// Perform some consistency checks
static_assert(sizeof(i8)  == 1, "i8  size mismatch");
static_assert(sizeof(i16) == 2, "i16 size mismatch");
static_assert(sizeof(i32) == 4, "i32 size mismatch");
static_assert(sizeof(i64) == 8, "i64 size mismatch");
static_assert(sizeof(u8)  == 1, "u8  size mismatch");
static_assert(sizeof(u16) == 2, "u16 size mismatch");
static_assert(sizeof(u32) == 4, "u32 size mismatch");
static_assert(sizeof(u64) == 8, "u64 size mismatch");

Defaults
Emulator::defaults;

Emulator::Emulator()
{
    if constexpr (RUN_AHEAD_FRAMES > 0) ahead = std::make_unique<C64>(*this, 1);

    cmdQueue.onFull = [this] { main.msgQueue.put(Msg::QUEUE_FULL); };
}

Emulator::~Emulator()
{
    halt();
}

void
Emulator::launch(const void *listener, Callback *func)
{
    if (LAUNCH_ERROR) throw CoreError(CoreError::LAUNCH_FAILED);
    if (isLaunched()) throw CoreError(CoreError::ALREADY_LAUNCHED);

    // Connect the listener to the message queue of the main instance
    if (listener && func) { main.msgQueue.setListener(listener, func); }

    // Disable the message queue of the run-ahead instance
    if (ahead) ahead->msgQueue.disable();

    // Launch the emulator thread
    Thread::launch();
}

void
Emulator::_initialize()
{
    baseTime = utl::Time::now();

    // Make sure this function is only called once
    if (isInitialized()) throw CoreError(CoreError::ALREADY_LAUNCHED);

    // Initialize all components
    main.initialize();
    if (ahead) ahead->initialize();

    // Setup the default configuration
    revertToDefaultConfig();

    // Get the runahead instance up-to-date
    if (ahead) *ahead = main;

    // Switch state
    state = ExecState::OFF;
}

void
Emulator::raise(Fault fault) const
{
    switch (fault) {

        case Fault::NOT_LAUNCHED:

            throw CoreError(CoreError::NOT_LAUNCHED,
                            "The emulator thread has not been launched yet. Missing call to launch().");

        case Fault::SNAP_CORRUPTED:

            throw MediaError(MediaError::SNAP_CORRUPTED);
    }

    fatalError;
}

void
Emulator::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Defaults) {

        defaults.dump(category, os);
    }

    if (category == Category::RunAhead) {

        os << "Primary instance:" << std::endl << std::endl;

        os << tab("Frame");
        os << dec(main.frame) << std::endl;
        os << tab("Beam");
        os << "(" << dec(main.scanline) << "," << dec(main.rasterCycle) << ")" << std::endl;
        os << tab("Cycle");
        os << dec(main.cpu.clock) << std::endl << std::endl;

        if (ahead) {

            os << "Run-ahead instance:" << std::endl << std::endl;

            os << tab("Clone nr");
            os << dec(clones) << std::endl;
            os << tab("Frame");
            os << dec(ahead->frame) << std::endl;
            os << tab("Beam");
            os << " (" << dec(ahead->scanline) << "," << dec(ahead->rasterCycle) << ")" << std::endl;
            os << tab("Cycle");
            os << dec(ahead->cpu.clock) << std::endl;
        }
    }

    if (category == Category::State) {

        os << tab("Execution state");
        os << ExecStateEnum::key(state) << std::endl;
        os << tab("Power");
        os << bol(isPoweredOn()) << std::endl;
        os << tab("Running");
        os << bol(isRunning()) << std::endl;
        os << tab("Suspended");
        os << bol(isSuspended()) << std::endl;
        os << tab("Warping");
        os << bol(isWarping()) << std::endl;
        os << tab("Tracking");
        os << bol(isTracking()) << std::endl;
        os << std::endl;
    }
}

EmulatorInfo
Emulator::cacheInfo() const
{
    EmulatorInfo result = { };

    {   SYNCHRONIZED

        result.state = state;
        result.powered = isPoweredOn();
        result.paused = isPaused();
        result.running = isRunning();
        result.suspended = isSuspended();
        result.warping = isWarping();
        result.tracking = isTracking();
    }

    return result;
}

EmulatorMetrics
Emulator::cacheMetrics() const
{
    EmulatorMetrics result = { };

    {   SYNCHRONIZED

        result.cpuLoad = cpuLoad;
        result.fps = fps;
        result.mhz = mhz;
        result.resyncs = resyncs;
        result.clones = clones;
    }

    return result;
}

i64
Emulator::get(Opt opt, isize objid) const
{
    return main.get(opt, objid);
}

void
Emulator::check(Opt opt, i64 value, const std::vector<isize> objids)
{
    return main.check(opt, value, objids);
}

void
Emulator::set(Opt opt, i64 value, const std::vector<isize> objids)
{
    main.set(opt, value, objids);
}

void
Emulator::set(Opt opt, const string &value, const std::vector<isize> objids)
{
    set(opt, OptionParser::parse(opt, value), objids);
}

void
Emulator::set(const string &opt, const string &value, const std::vector<isize> objids)
{
    set(Opt(utl::parseEnum<OptEnum>(opt)), value, objids);
}

void
Emulator::set(ModelPreset model)
{
    main.set(model);
}

void
Emulator::set(MonitorPreset monitor)
{
    main.set(monitor);
}

void
Emulator::set(ProfilePreset profile)
{
    main.set(profile);
}

void
Emulator::revertToDefaultConfig()
{
    // Power off
    powerOff();

    // Setup the default configuration
    main.resetConfig();
    if (ahead) ahead->resetConfig();

    // Perform a hard reset
    main.hardReset();
    if (ahead) ahead->hardReset();
}

void
Emulator::revertToFactoryConfig(std::vector<Class> exclude)
{
    // Power off
    powerOff();

    // Setup the factory configuration
    main.resetConfigToFactory(exclude);
    if (ahead) ahead->resetConfigToFactory(exclude);

    // Perform a hard reset
    main.hardReset();
    if (ahead) ahead->hardReset();
}

void
Emulator::update()
{
    // Switch warp mode on or off
    // Source 7 lies outside the public range (0...6), so clients cannot interfere
    shouldWarp() ? warpOn(7) : warpOff(7);

    // Process all commands
    main.update(cmdQueue);

    measureFrequency();
}

void
Emulator::measureFrequency()
{
    auto elapsed = mhzClock.getElapsedTime().asSeconds();
    if (elapsed < 0.2) return;

    auto cycles = i64(main.cpu.clock) - mhzCycle;

    mhzClock.restart();
    mhzCycle += cycles;

    // Skip this measurement if the clock has been set back (e.g., by a reset)
    if (cycles < 0) return;

    mhz = 0.5 * mhz + 0.5 * double(cycles) / elapsed / 1000000.0;
}

bool
Emulator::shouldWarp() const
{
    auto &config = main.getConfig();

    if (main.cpu.clock < C64::sec(double(config.warpBoot))) {

        return true;

    } else {

        switch (config.warpMode) {

            case Warp::AUTO:     return main.iec.isTransferring();
            case Warp::NEVER:    return false;
            case Warp::ALWAYS:   return true;

            default:
                fatalError;
        }
    }
}

isize
Emulator::missingFrames() const
{
    auto &config = main.getConfig();

    // In VSYNC mode, compute exactly one frame per wakeup call
    if (config.vsync) return 1;

    // Compute the elapsed time
    auto elapsed = utl::Time::now() - baseTime;

    // Compute which frame should be reached by now
    auto target = elapsed.asNanoseconds() * i64(main.refreshRate()) / 1000000000;

    // Compute the number of missing frames
    return isize(target - frameCounter);
}

void
Emulator::computeFrame()
{
    auto &config = main.getConfig();

    if (config.runAhead > 0) {

        try {

            // Run the main instance
            main.computeFrame();

            // Recreate the run-ahead instance if necessary
            if (isDirty || RUA_ON_STEROIDS) recreateRunAheadInstance();

            // Run the runahead instance
            ahead->computeFrame();

        } catch (StateChangeException &) {

            isDirty = true;
            throw;
        }

    } else {

        // Only run the main instance
        main.computeFrame();
    }
}

void
Emulator::checkReady()
{
    main.checkReady();
}

void
Emulator::cloneRunAheadInstance()
{
    clones++;

    // Recreate the runahead instance from scratch
    assert(ahead);
    *ahead = main; isDirty = false;

    if CONSTEXPR (RUA_CHECKSUM) {
        
        if (*ahead != main) {
            
            main.diff(*ahead);
            logmsg(LOG_FATAL, "Corrupted run-ahead clone detected");
            fatalError;
        }
    }
}

void
Emulator::recreateRunAheadInstance()
{
    assert(main.config.runAhead > 0);

    auto &config = main.getConfig();

    // Clone the main instance
    if CONSTEXPR (LOG_RUA != LOG_OFF) {
        utl::StopWatch watch("Run-ahead: Clone");
        cloneRunAheadInstance();
    } else {
        cloneRunAheadInstance();
    }

    // Advance to the proper frame
    if CONSTEXPR (LOG_RUA != LOG_OFF) {
        utl::StopWatch watch("Run-ahead: Fast-forward");
        ahead->fastForward(config.runAhead - 1);
    } else {
        ahead->fastForward(config.runAhead - 1);
    }
}

void
Emulator::hardReset()
{
    main.hardReset();
}

void
Emulator::softReset()
{
    main.softReset();
}

void
Emulator::stepInto()
{
    if (isRunning()) throw CoreError(CoreError::RUNNING);


    main.stepTo = { };
    main.setFlag(RL::SINGLE_STEP);
    run();
}

void 
Emulator::stepOver()
{
    if (isRunning()) throw CoreError(CoreError::RUNNING);


    main.stepTo = main.cpu.getAddressOfNextInstruction();
    main.setFlag(RL::SINGLE_STEP);
    run();
}

void
Emulator::stepCycle()
{
    if (isRunning()) throw CoreError(CoreError::RUNNING);

    main.setFlag(RL::SINGLE_CYCLE);
    run();
}

void
Emulator::finishLine()
{
    if (isRunning()) throw CoreError(CoreError::RUNNING);

    main.setFlag(RL::FINISH_LINE);
    run();
}

void
Emulator::finishFrame()
{
    if (isRunning()) throw CoreError(CoreError::RUNNING);

    main.setFlag(RL::FINISH_FRAME);
    run();
}

const Texture &
Emulator::getTexture() const
{
    if (isRunning()) {

        // In run-ahead mode, return the texture from the run-ahead instance
        if (main.config.runAhead > 0) {
            return ahead->videoPort.getTexture();
        }

        // In run-behind mode, return a texture from the texture buffer
        if (main.config.runAhead < 0) {
            return main.videoPort.getTexture(main.config.runAhead);
        }
    }

    // Return the most recent texture from the main instance
    return main.videoPort.getTexture();
}

const Texture &
Emulator::getXrayTexture() const
{
    if (isRunning()) {

        // In run-ahead mode, return the texture from the run-ahead instance
        if (main.config.runAhead > 0) {
            return ahead->videoPort.getXrayTexture();
        }

        // In run-behind mode, return a texture from the texture buffer
        if (main.config.runAhead < 0) {
            return main.videoPort.getXrayTexture(main.config.runAhead);
        }
    }

    // Return the most recent texture from the main instance
    return main.videoPort.getXrayTexture();
}

void
Emulator::put(const Command &cmd, const string &str)
{
    cmdQueue.put(cmd, str);
}

void
Emulator::put(const Command &cmd, const string &str, CmdQueue::Completion completion)
{
    cmdQueue.put(cmd, str, std::move(completion));
}

std::future<void>
Emulator::send(const Command &cmd, const string &str)
{
    // The promise travels with the handler. If the handler is destroyed
    // without having been called, get() throws std::future_error.
    auto promise = std::make_shared<std::promise<void>>();
    auto future = promise->get_future();

    cmdQueue.put(cmd, str, [promise](std::exception_ptr error) {

        if (error) { promise->set_exception(error); } else { promise->set_value(); }
    });

    return future;
}

void
Emulator::call(const std::function<void()> &fn)
{
    // Throws if the emulator thread cannot carry out the request (see sendAndWait)
    sendAndWait(Command(Cmd::CALL, i64(0), i64(&fn)));
}

void
Emulator::callAsync(std::function<void()> fn, CmdQueue::Completion done)
{
    /* The function must outlive this call. It is kept alive by the completion
     * handler, which the queue holds until the command has been carried out
     * or dropped, so that nobody has to take care of freeing it.
     */
    auto holder = std::make_shared<std::function<void()>>(std::move(fn));

    put(Command(Cmd::CALL, i64(0), i64(holder.get())), "",
        [holder, handler = std::move(done)](std::exception_ptr error) {

        if (handler) handler(error);
    });
}

void
Emulator::sendAndWait(const Command &cmd, const string &str)
{
    // Refuse to wait if the command would never be carried out
    if (isEmulatorThread()) {
        throw CoreError(CoreError::NOT_LAUNCHED, "The emulator thread cannot wait for itself.");
    }

    if (!isLaunched()) {
        throw CoreError(CoreError::NOT_LAUNCHED);
    }
    if (isHalted()) {
        throw CoreError(CoreError::NOT_LAUNCHED, "The emulator thread has been halted.");
    }
    // The command would never be carried out while this thread keeps the emulator suspended
    if (isSuspendedByCurrentThread()) {
        throw CoreError(CoreError::NOT_LAUNCHED, "The emulator thread is suspended by the calling thread.");
    }

    auto future = send(cmd, str);

    // The thread sleeps between frames, so nudge it rather than wait for it
    wakeUp();

    // Wait, but keep an eye on the thread, which might halt in the meantime
    while (future.wait_for(std::chrono::milliseconds(50)) != std::future_status::ready) {

        if (isHalted()) throw CoreError(CoreError::NOT_LAUNCHED, "The emulator thread has been halted.");
    }

    // Rethrows the exception of a failed command
    future.get();
}

}
