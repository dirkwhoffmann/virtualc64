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

    // Indicates if a command is being executed
    bool executing = false;

    // Identifier of the most recently opened job
    isize lastJob = 0;

    // Job of the command being executed
    isize currentJob = 0;

    /* Remaining emulated frames of a pending 'wait' command (0 = no wait).
     * The counter is not part of the emulator state. It is neither
     * serialized nor cloned, so snapshots, resets, and the run-ahead
     * instance leave it alone.
     */
    std::atomic<isize> waitFrames = 0;

    // Job that is suspended by the pending 'wait' command
    isize waitJob = 0;

public:

    CommandSet commandSet() const { return console.getCommandSet(); }

    bool inCommandShell() const { return commandSet() == CommandSet::Commander; }
    bool inDebugShell() const { return commandSet() == CommandSet::Debugger; }

    // Returns true while a command is being executed (e.g., inside a script)
    bool isExecuting() const { return executing; }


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
    // Waiting
    //

public:

    /* Suspends the command queue for the given amount of emulated time. The
     * function is called by the 'wait' command. The running command finishes
     * normally, and the queue resumes once the emulator has computed enough
     * frames. If the emulator stops running in the meantime (pause, CPU jam,
     * breakpoint, power off), the suspended job is aborted with an error.
     *
     * Throws if the emulator is not running, as the wait would never end.
     */
    void suspend(double seconds);

    /* Indicates that the command queue is suspended. Without the check, any
     * other source of a Cmd::RSH_EXECUTE -- a nested 'source', a second
     * --exec argument, an RPC request, a command typed into the shell --
     * would drain the pending commands right away and run the rest of the
     * script through the wait.
     */
    bool waiting() const { return waitFrames > 0; }

    // Counts down a pending wait (called by the C64 at the end of each frame)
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
    void _pause() override;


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
