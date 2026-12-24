// -----------------------------------------------------------------------------
// This file is part of corelib - The emulator core framework
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#include "Thread.h"
#include "coredebug.h"
#include "utl/hints.h"
#include "utl/abilities/LogMacros.h"
#include "utl/support/Bits.h"
#include "utl/chrono.h"
#include <cassert>
#include <iostream>

namespace corelib {

void
Thread::launch()
{
    assert(!isLaunched());
    assert(!isInitialized());

    // Start the thread and enter the main function
    thread = std::thread(&Thread::runLoop, this);

    // Wait until the thread is fully initialized
    initLatch.wait();

    assert(isLaunched());
    assert(isInitialized());
}

void
Thread::initialize()
{
    // Initialize the emulator
    _initialize();

    // Mark the thread as initialized
    initLatch.count_down();
}

void
Thread::resync()
{
    resyncs++;
    baseTime = utl::Time::now();
    frameCounter = 0;
}

void
Thread::execute()
{
    // Only proceed if the emulator is running
    if (!isRunning()) return;

    // Determine the number of overdue frames
    isize missing = warp ? 1 : missingFrames();

    if (std::abs(missing) <= 5) {

        lock.lock();
        loadClock.go();

        try {

            // Execute all missing frames
            for (isize i = 0; i < missing; i++, frameCounter++) {

                // Execute a single frame
                computeFrame();
            }

        } catch (StateChangeException &exc) {

            // Serve a state change request
            switchState((ExecState)exc.payload);
        }

        loadClock.stop();
        lock.unlock();

    } else {

        // The emulator is out of sync
        if (missing > 0) {
            logmsg(LOG_RUN, "Emulation is way too slow (%td frames behind)\n", missing);
        } else {
            logmsg(LOG_RUN, "Emulation is way too fast (%td time slices ahead)\n", -missing);
        }

        resync();
    }
}

void
Thread::sleep()
{
    // Wait for a pending suspension to finish
    suspensionLock.lock();
    suspensionLock.unlock();

    // Don't sleep if the emulator is running in warp mode
    if (warp && isRunning()) return;
    /*
    // Don't sleep if the emulator is running in warp mode and no suspension is pending
    if (warp && isRunning() && suspensionLock.tryLock()) {

        suspensionLock.unlock();
        return;
    }
    */

    // Set a timeout to prevent the thread from stalling
    auto timeout = utl::Time::milliseconds(50);

    // Wait for the next pulse
    waitForWakeUp(timeout);
}

void
Thread::computeStats()
{
    if (statsCounter++ == 32) {

        auto used  = loadClock.getElapsedTime().asSeconds();
        auto total = nonstopClock.getElapsedTime().asSeconds();

        loadClock.restart();
        loadClock.stop();
        nonstopClock.restart();

        cpuLoad = 0.3 * cpuLoad + 0.7 * used / total;
        fps = 0.3 * fps + 0.7 * double(statsCounter) / total;

        statsCounter = 0;
    }
}

void
Thread::runLoop()
{
    initialize();

    while (state != ExecState::HALTED) {

        /* Prepare for the next frame. Processing the command queue changes
         * the emulator state, so it is protected like the computation of a
         * frame: a thread that has suspended the emulator never overlaps
         * with it. The lock is not held while the thread sleeps.
         */
        {   std::lock_guard<utl::ReentrantMutex> guard(lock);

            update();
        }

        // Compute missing frames
        execute();

        // Synchronize timing
        sleep();

        // Compute statistics
        computeStats();
    }
}

void
Thread::switchState(ExecState newState)
{
    assert(isEmulatorThread() || !isRunning());

    auto invalid = [&]() {

        logmsg(LOG_FATAL, "Invalid state transition: %s -> %s\n",
                     ExecStateEnum::key(state), ExecStateEnum::key(newState));
        assert(false);
    };

    logmsg(LOG_RUN,
          "switchState: %s -> %s\n",
          ExecStateEnum::key(state), ExecStateEnum::key(newState));

    if (!isLaunched()) raise(Fault::NOT_LAUNCHED);

    while (state != newState) {

        switch (newState) {

            case ExecState::OFF:

                switch (state) {

                    case ExecState::PAUSED:     state = ExecState::OFF; _powerOff(); break;
                    case ExecState::RUNNING:    state = ExecState::PAUSED; _pause(); break;

                    default:
                        invalid();
                }
                break;

            case ExecState::PAUSED:

                switch (state) {

                    case ExecState::OFF:        state = ExecState::PAUSED; _powerOn(); break;
                    case ExecState::RUNNING:    state = ExecState::PAUSED; _pause(); break;

                    default:
                        invalid();
                }
                break;

            case ExecState::RUNNING:

                switch (state) {

                    case ExecState::OFF:        state = ExecState::PAUSED; _powerOn(); break;
                    case ExecState::PAUSED:     state = ExecState::RUNNING; _run(); break;

                    default:
                        invalid();
                }
                break;

            case ExecState::HALTED:

                switch (state) {

                    case ExecState::OFF:     state = ExecState::HALTED; _halt(); break;
                    case ExecState::PAUSED:  state = ExecState::OFF; _powerOff(); break;
                    case ExecState::RUNNING: state = ExecState::PAUSED; _pause(); break;

                    default:
                        invalid();
                }
                break;

            default:
                fatalError;
        }
    }

    logmsg(LOG_RUN, "switchState: %s\n", ExecStateEnum::key(state));
    assert(state == newState);
}

void
Thread::powerOn()
{
    logmsg(LOG_RUN, "powerOn()\n");

    if (isPoweredOff()) {

        switchState(ExecState::PAUSED);
    }
}

void
Thread::powerOff()
{
    logmsg(LOG_RUN, "powerOff()\n");

    if (!isPoweredOff()) {

        switchState(ExecState::OFF);
    }
}

void
Thread::run()
{
    logmsg(LOG_RUN, "run()\n");

    if (!isRunning()) {

        // Throw an exception if the emulator is not ready to run
        checkReady();

        switchState(ExecState::RUNNING);
    }
}

void
Thread::pause()
{
    logmsg(LOG_RUN, "pause()\n");

    if (isRunning()) {

        switchState(ExecState::PAUSED);
    }
}

void
Thread::halt()
{
    logmsg(LOG_RUN, "halt()\n");

    if (isLaunched() && state != ExecState::HALTED) {

        switchState(ExecState::HALTED);
    }
}

void
Thread::warpOn(isize source)
{
    assert(source >= 0 && source < 8);

    if (!GET_BIT(warp, source)) {

        auto old = warp;
        SET_BIT(warp, source);
        if (!!old != !!warp) _warpOn();
    }
}

void
Thread::warpOff(isize source)
{
    assert(source >= 0 && source < 8);

    if (GET_BIT(warp, source)) {

        auto old = warp;
        CLR_BIT(warp, source);
        if (!!old != !!warp) _warpOff();
    }
}

void
Thread::trackOn(isize source)
{
    assert(source >= 0 && source < 8);

    if (!GET_BIT(track, source)) {

        auto old = track;
        SET_BIT(track, source);
        if (!!old != !!track) _trackOn();
    }
}

void
Thread::trackOff(isize source)
{
    assert(source >= 0 && source < 8);

    if (GET_BIT(track, source)) {

        auto old = track;
        CLR_BIT(track, source);
        if (!!old != !!track) _trackOff();
    }
}

void
Thread::wakeUp()
{
    // logmsg(LOG_RUN, "wakeup: %lld us\n", wakeupClock.restart().asMicroseconds());
    Wakeable::wakeUp();
}

void
Thread::suspend() const
{
    assert(isUserThread());

    /* Only one thread can hold the suspension at a time. A thread that
     * already holds it can suspend again (nested suspensions), any other
     * thread waits here until the holder has resumed the emulator.
     */
    suspensionLock.lock();
    lock.lock();

    if (suspendDepth++ == 0) suspender = std::this_thread::get_id();

    logmsg(LOG_RUN, "Suspended (%td)\n", suspendDepth);
}

void
Thread::resume() const
{
    assert(isUserThread());

    if (!isSuspendedByCurrentThread()) {

        logmsg(LOG_FATAL, "resume() called with no call to suspend()\n");
        return;
    }

    logmsg(LOG_RUN, "Resuming (%td)...\n", suspendDepth);

    if (--suspendDepth == 0) suspender = std::thread::id();

    lock.unlock();
    suspensionLock.unlock();
}

}
