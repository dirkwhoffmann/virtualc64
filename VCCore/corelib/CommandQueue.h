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

#pragma once

#include "CoreObject.h"
#include "coredebug.h"
#include "utl/abilities/LogMacros.h"
#include "utl/abilities/Synchronizable.h"
#include "utl/storage/RingBuffer.h"
#include <atomic>
#include <deque>
#include <exception>
#include <functional>
#include <stdexcept>

namespace corelib {

/* Command queue
 *
 * Command is the emulator's command type. It has to provide the elements type,
 * value, and str. CmdEnum translates command types into strings.
 */
template <class Command, class CmdEnum>
class CommandQueue : public CoreObject, utl::Synchronizable {

public:

    /* Maximum number of pending commands. A queue only fills up when nobody
     * carries out commands for a long time (e.g., because a thread forgot to
     * resume a suspended emulator) or when no emulator thread has been
     * launched yet. A command that arrives at a full queue is dropped.
     */
    static constexpr isize CAPACITY = 65536;

    /* Completion handler of a command.
     *
     * Invoked on the emulator thread once the command has been carried out.
     * The argument is null on success and holds the exception otherwise. If
     * the command never makes it into the queue (the queue is full), the
     * handler is called with an exception right away, on the sender's thread.
     *
     * Handlers must be short and must not block, call wait(), or touch UI
     * objects. Capture shared ownership (e.g., a shared_ptr), not references:
     * the handler runs later and on another thread.
     */
    using Completion = std::function<void(std::exception_ptr)>;

private:

    /// A pending command together with its attachments
    struct Entry {

        Command cmd;
        string str;
        Completion completion;
    };

    /// All pending commands
    std::deque<Entry> entries;

    /// The attached string of the command that has been polled last
    string current;

    /// Indicates that a command has been dropped since the queue was last below its capacity
    bool overflowing = false;

public:

    /// Indicates if the queue is empty
    std::atomic<bool> empty = true;

    /* Called (on the sender's thread, outside the queue's lock) when a command
     * is dropped. It is called once per overflow, not once per dropped command.
     */
    std::function<void()> onFull;

    //
    // Methods
    //

private:

    const char *objectName() const override { return "CmdQueue"; }


    //
    // Managing the queue
    //

public:

    // Sends a command
    void put(const Command &cmd, const string &str = "", Completion completion = nullptr);

    /* Polls a command together with its completion handler (may be empty).
     * The attached string stays valid until the next call.
     */
    bool poll(Command &cmd, Completion &completion);
};


//
// Implementation
//

template <class Command, class CmdEnum> void
CommandQueue<Command, CmdEnum>::put(const Command &cmd, const string &str, Completion completion)
{
    bool lost = false;
    bool announce = false;

    {   SYNCHRONIZED

        logmsg(LOG_CMD, "%s [%llx]\n", CmdEnum::key(cmd.type), cmd.value);

        if (isize(entries.size()) < CAPACITY) {

            entries.push_back(Entry { cmd, str, std::move(completion) });

        } else {

            logmsg(LOG_WARN, "Command lost: %s [%llx]\n", CmdEnum::key(cmd.type), cmd.value);
            lost = true;
            announce = !overflowing;
            overflowing = true;
        }

        empty = false;
    }

    // Don't leave a waiting sender hanging
    if (lost && completion) {
        completion(std::make_exception_ptr(std::runtime_error("Command queue is full")));
    }

    // Tell the application once per overflow
    if (announce && onFull) onFull();
}

template <class Command, class CmdEnum> bool
CommandQueue<Command, CmdEnum>::poll(Command &cmd, Completion &completion)
{
    if (empty) return false;

    {   SYNCHRONIZED

        if (entries.empty()) { empty = true; return false; }

        auto &entry = entries.front();

        // Keep the attached string alive until the next call
        current = std::move(entry.str);
        cmd = entry.cmd;
        cmd.str = current.c_str();
        completion = std::move(entry.completion);

        entries.pop_front();
        if (isize(entries.size()) < CAPACITY) overflowing = false;
        empty = entries.empty();

        return true;
    }
}

}
