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

#include "RetroShellTypes.h"
#include "SubComponent.h"
#include "Console.h"
#include "TextStorage.h"
#include <sstream>
#include <fstream>
#include <functional>
#include <atomic>

/* RetroShell is a text-based command shell capable of controlling the emulator.
 * The shell consists of a single console whose command tree is replaced when
 * the user switches between the following command sets:
 *
 * 1. Commmander:
 *
 *    This command set is the default and offers various command for
 *    configuring the emulator and performing actions such as ejecting a disk.
 *
 * 2. Debugger:
 *
 *    This command set offers multiple debug command similar to the ones found in
 *    debug monitor. E.g., it is possible to inspect the registers of various
 *    components or generating a memory dump.
 *
 * 3. Navigator:
 *
 *    This command set allows to import floppy disks and analyze their CBM file
 *    system.
 */

namespace vc64 {

class RetroShell final : public SubComponent {

    Descriptions descriptions = {
        {
            .type           = Class::RetroShell,
            .name           = "RetroShell",
            .description    = "Retro Shell",
            .shell          = ""
        },
        {
            .type           = Class::RetroShell,
            .name           = "RshShell",
            .description    = "RetroShell Server Shell",
            .shell          = ""
        },
        {
            .type           = Class::RetroShell,
            .name           = "RpcShell",
            .description    = "RPC Server Shell",
            .shell          = ""
        }
    };

    Options options = {

    };

    TextStorage storage;

public:

    // The console
    Console console = Console(c64, *this, objid, storage);

    // Indicates if the console has new contents
    bool isDirty = false;

private:

    // Command queue (stores all pending commands)
    std::vector<InputLine> commands;

    // Command set to switch to once the running command has finished
    optional<CommandSet> nextCommandSet;

    // Identifier of the most recently opened job
    isize lastJob = 0;

    // The command being executed (nullptr if none)
    const InputLine *running = nullptr;

public:

    CommandSet commandSet() const { return console.getCommandSet(); }

    bool inCommandShell() const { return commandSet() == CommandSet::Commander; }
    bool inDebugShell() const { return commandSet() == CommandSet::Debugger; }
    bool inNavigator() const { return commandSet() == CommandSet::Navigator; }

    // Returns true while a command is being executed (e.g., inside a script)
    bool isExecuting() const { return running != nullptr; }

    // Returns the command being executed (nullptr if none)
    const InputLine *runningLine() const { return running; }


    //
    // Initializing
    //

public:

    RetroShell(C64& ref, isize id);
    RetroShell& operator= (const RetroShell& other) { return *this; }

    // Returns true for the emulator's main shell
    bool isPrimary() const { return objid == 0; }

    // Starts a fresh session (wipes the console, returns to the Commander)
    void newSession();


    //
    // Delaying
    //

public:

    /* Converts a time specification into frames. The specification is a
     * number with an optional unit: 's' (seconds, the default), 'ms'
     * (milliseconds), or 'f' (frames). Seconds are converted with the frame
     * rate of the emulated machine, rounding up.
     */
    isize frames(double seconds) const;
    isize frames(const string &time) const;

    /* Schedules a line of the running job for delayed execution. The line is
     * put at the front of the queue, i.e., it runs next, after the given
     * number of frames. Meanwhile, the queue is blocked. Only computed
     * frames count, so the delay halts while the emulator is paused or
     * powered off and continues afterwards. The delay is not part of the
     * emulator state. Snapshots, resets, and the run-ahead instance leave it
     * alone.
     *
     * Throws if the emulator is not running.
     */
    void schedule(InputLine line, isize frames);

    // Schedules a command that inherits its origin from the running command
    void schedule(const string &command, isize frames);

    // Blocks the queue for the given number of frames (a delay without action)
    void suspend(isize frames) { schedule(InputLine { .type = InputLine::Source::SCRIPT }, frames); }

    /* Indicates that the command queue is blocked by a delayed line. Without
     * the check, any other source of a Cmd::RSH_EXECUTE -- a nested
     * 'source', a second --exec argument, an RPC request, a command typed
     * into the shell -- would drain the pending commands right away and run
     * the rest of the script through the delay. The caller must hold the
     * lock.
     */
    bool waiting() const { return !commands.empty() && commands.front().delay > 0; }

    // Counts down a pending delay (called by the C64 at the end of each frame)
    void endFrame();


    //
    // Methods from Serializable
    //

public:

    template <class T> void serialize(T& worker) { } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override { }
    void _initialize() override;


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<RetroShellInfo> info = utl::Backed<RetroShellInfo>([this] { return cacheInfo(); });

    RetroShellInfo cacheInfo() const;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Managing the command set
    //

public:

    /* Requests a switch to another command set. The switch replaces the
     * command tree, which also owns the handler of the running command.
     * Hence, it is postponed until the handler has returned (see
     * switchConsole()).
     */
    void enterConsole(CommandSet cs) { nextCommandSet = cs; }
    void enterCommander() { enterConsole(CommandSet::Commander); }
    void enterDebugger() { enterConsole(CommandSet::Debugger); }
    void enterNavigator() { enterConsole(CommandSet::Navigator); }

    // Performs a pending command set switch
    void switchConsole();


    //
    // Executing commands
    //

public:

    /* The functions below add commands to the list of pending commands. Each
     * call opens a new job and returns its identifier, except when it is made
     * by a running command (e.g., 'source'), which extends the running job
     * instead. Once a job is over,
     * RetroShell sends exactly one Msg::RSH_DONE or Msg::RSH_ERROR carrying
     * the shell id in 'value' and the job id in 'value2'.
     */

    // Adds a command to the list of pending commands
    isize asyncExec(const string &command, bool append = true);
    isize asyncExec(const InputLine &command, bool append = true);

    // Adds the commands of a shell script to the list of pending commands
    isize asyncExecScript(const fs::path &path);
    isize asyncExecScript(const std::ifstream &fs);
    isize asyncExecScript(std::stringstream &ss, bool append = true);
    isize asyncExecScript(const string &contents);

    // Aborts all pending jobs
    void abortScript();

    // Executes all pending commands
    void exec();


private:

    // Executes a single pending command
    void exec(const InputLine &cmd);

    // Returns the job a new command belongs to
    isize nextJob();

    // Reports the end of a job if none of its commands is pending
    void finish(isize job);

    // Drops all pending commands and reports the failure of all their jobs
    void fail(isize job, std::exception_ptr error);


    //
    // Bridge functions
    //

public:

    RetroShell &operator<<(char value);
    RetroShell &operator<<(const char *value);
    RetroShell &operator<<(const string &value);
    RetroShell &operator<<(int value);
    RetroShell &operator<<(unsigned int value);
    RetroShell &operator<<(long value);
    RetroShell &operator<<(unsigned long value);
    RetroShell &operator<<(long long value);
    RetroShell &operator<<(unsigned long long value);
    RetroShell &operator<<(std::stringstream &stream);
    RetroShell &operator<<(const vspace &value);

    string prompt() { return console.prompt(); }
    const char *text();
    isize cursorRel();
    void press(RSKey key, bool shift = false);
    void press(char c);
    void press(const string &s);
    void setStream(std::ostream &os);
};

}
