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
#include "RetroShell.h"
#include "RSError.h"
#include "Emulator.h"
#include <algorithm>
#include <cmath>
#include <istream>
#include <sstream>

namespace vc64 {

RetroShell::RetroShell(C64& ref, isize id) : SubComponent(ref, id)
{
    subComponents = std::vector<CoreComponent *> {

        &console
    };
}

isize
RetroShell::frames(double seconds) const
{
    return isize(std::ceil(seconds * vic.getFps()));
}

isize
RetroShell::frames(const string &time) const
{
    // Split the specification into a number and a unit
    auto pos = time.find_first_not_of("0123456789.");
    auto num = time.substr(0, pos);
    auto unit = pos == string::npos ? "" : time.substr(pos);

    double value;
    try {
        if (num.empty()) throw std::invalid_argument(time);
        usize len; value = std::stod(num, &len);
        if (len != num.size()) throw std::invalid_argument(time);
    } catch (...) {
        throw RSError(RSError::GENERIC, "Invalid time: " + time);
    }

    if (unit == "" || unit == "s") return frames(value);
    if (unit == "ms") return frames(value / 1000.0);
    if (unit == "f" && value == std::floor(value)) return isize(value);

    throw RSError(RSError::GENERIC, "Invalid time: " + time);
}

void
RetroShell::schedule(InputLine line, isize frames)
{
    if (!emulator.isRunning()) {
        throw RSError(RSError::GENERIC, "The emulator is not running");
    }

    {   SYNCHRONIZED

        // The line belongs to the running job and runs next
        line.job = running ? running->job : 0;
        line.delay = std::max(frames, isize(0));
        commands.insert(commands.begin(), line);
    }
}

void
RetroShell::schedule(const string &command, isize frames)
{
    InputLine line = { .type = InputLine::Source::SCRIPT, .input = command };
    if (running) { line.id = running->id; line.type = running->type; }

    schedule(line, frames);
}

void
RetroShell::endFrame()
{
    {   SYNCHRONIZED

        if (!waiting() || --commands.front().delay > 0) return;

        // The delay is over. Execute the line in the next update cycle.
        emulator.put(Command(Cmd::RSH_EXECUTE));
    }
}

void
RetroShell::newSession()
{
    /* Called from the server threads. The lock keeps us from rebuilding the
     * command tree while the emulator thread is walking it.
     */
    {   SYNCHRONIZED

        commands = { };
        console.clear();
        enterCommander();
        switchConsole();
    }
}

void
RetroShell::_initialize()
{
    // The main shell boots into the Commander. The remote shells stay idle
    // until a client connects.
    if (isPrimary()) {

        SYNCHRONIZED

        exec(InputLine { .input = "commander" });
        if (console.lastLineIsEmpty()) *this << console.prompt();
    }
}

RetroShellInfo
RetroShell::cacheInfo() const
{
    RetroShellInfo result = { };

    {   SYNCHRONIZED

        result.console = isize(console.getCommandSet());
        result.cursorRel = console.cursorRel();
    }

    return result;
}

void
RetroShell::switchConsole()
{
    if (!nextCommandSet) return;

    auto cs = *nextCommandSet;
    nextCommandSet = { };

    // Replace the command tree
    console.setCommandSet(cs);

    // Inform the GUI about the change
    msgQueue.put(Msg::RSH_SWITCH, objid, isize(cs));
}

isize
RetroShell::nextJob()
{
    /* Commands issued by a running command (e.g., by 'source') extend the
     * running job. Other threads cannot get here while a command is running,
     * because exec() holds the lock.
     */
    return running ? running->job : ++lastJob;
}

isize
RetroShell::asyncExec(const string &command, bool append)
{
    return asyncExec(InputLine { .type = InputLine::Source::USER, .input = command }, append);
}

isize
RetroShell::asyncExec(const InputLine &command, bool append)
{
    {   SYNCHRONIZED

        // Join the running job or open a new one
        auto line = command;
        line.job = nextJob();
        line.delay = 0;

        // Feed the command into the command queue
        if (append) {
            commands.push_back(line);
        } else {
            commands.insert(commands.begin(), line);
        }

        // Process the command queue in the next update cycle
        emulator.put(Command(Cmd::RSH_EXECUTE));

        return line.job;
    }
}

isize
RetroShell::asyncExecScript(std::stringstream &ss, bool append)
{
    {   SYNCHRONIZED

        // Join the running job or open a new one
        auto job = nextJob();

        std::vector<InputLine> lines;
        std::string line;
        isize nr = 1;

        while (std::getline(ss, line)) {

            lines.push_back(InputLine {

                .id    = nr++,
                .type  = InputLine::Source::SCRIPT,
                .input = line,
                .job   = job
            });
        }

        // Prepended scripts run as a whole, before all pending commands
        commands.insert(append ? commands.end() : commands.begin(), lines.begin(), lines.end());
    
        /* An empty script has no lines that could complete the job. Process
         * the queue anyway, so that the job is reported like any other.
         */
        if (lines.empty()) finish(job);

        emulator.put(Command(Cmd::RSH_EXECUTE));

        return job;
    }
}

isize
RetroShell::asyncExecScript(const fs::path &path)
{
    std::ifstream fs(host.makeAbsolute(path));
    if (!fs) throw IOError(IOError::FILE_NOT_FOUND, path);

    return asyncExecScript(fs);
}

isize
RetroShell::asyncExecScript(const std::ifstream &fs)
{
    std::stringstream ss;
    ss << fs.rdbuf();
    return asyncExecScript(ss);
}

isize
RetroShell::asyncExecScript(const string &contents)
{
    std::stringstream ss;
    ss << contents;
    return asyncExecScript(ss);
}

void
RetroShell::abortScript()
{
    {   SYNCHRONIZED

        if (!commands.empty()) {

            fail(commands.front().job, std::make_exception_ptr(RSError(RSError::GENERIC, "Script aborted")));
        }
    }
}

void
RetroShell::exec()
{
    {   SYNCHRONIZED

        // Stay put while a delayed line is pending
        if (waiting()) return;

        // Only proceed if there is anything to process
        if (commands.empty()) return;

        while (!commands.empty()) {

            InputLine cmd = commands.front();
            commands.erase(commands.begin());

            try {

                exec(cmd);

            } catch (...) {

                fail(cmd.job, std::current_exception());
                break;
            }

            finish(cmd.job);

            if (waiting()) {

                // The command has scheduled a delayed line (e.g., 'wait')
                msgQueue.put(Msg::RSH_WAIT, objid, cmd.job);
                break;
            }
        }

        // Print prompt
        if (console.lastLineIsEmpty()) *this << console.prompt();
    }
}

void
RetroShell::finish(isize job)
{
    for (auto &cmd : commands) if (cmd.job == job) return;

    msgQueue.put(Msg::RSH_DONE, objid, job);
}

void
RetroShell::fail(isize job, std::exception_ptr error)
{
    // Collect the jobs that are dropped along with the failed one
    std::vector<isize> dropped;
    for (auto &cmd : commands) {

        if (cmd.job != job && std::find(dropped.begin(), dropped.end(), cmd.job) == dropped.end()) {
            dropped.push_back(cmd.job);
        }
    }

    // Remove all remaining commands, telling their senders why
    for (auto &cmd : commands) { if (cmd.completion) cmd.completion("", error); }
    commands = { };

    msgQueue.put(Msg::RSH_ERROR, objid, job);
    for (auto &it : dropped) msgQueue.put(Msg::RSH_ERROR, objid, it);
}

void
RetroShell::exec(const InputLine &cmd)
{
    // Note that a command is running, until this function is left
    struct Guard { const InputLine *&ptr; const InputLine *old; ~Guard() { ptr = old; } } guard { running, running };
    running = &cmd;

    try {

        // Call the interpreter
        console.exec(cmd);

    } catch (std::exception &) {

        // Rethrow the exception if the command is not prefixed with 'try'
        if (cmd.input.rfind("try", 0)) throw;
    }
}

RetroShell &
RetroShell::operator<<(char value)
{
    console << value;
    return *this;
}

RetroShell &
RetroShell::operator<<(const char *value)
{
    console << value;
    return *this;
}

RetroShell &
RetroShell::operator<<(const string &value)
{
    console << value;
    return *this;
}

RetroShell &
RetroShell::operator<<(int value)
{
    console << value;
    return *this;
}

RetroShell &
RetroShell::operator<<(unsigned int value)
{
    console << value;
    return *this;
}

RetroShell &
RetroShell::operator<<(long value)
{
    console << value;
    return *this;
}

RetroShell &
RetroShell::operator<<(unsigned long value)
{
    console << value;
    return *this;
}

RetroShell &
RetroShell::operator<<(long long value)
{
    console << value;
    return *this;
}

RetroShell &
RetroShell::operator<<(unsigned long long value)
{
    console << value;
    return *this;
}

RetroShell &
RetroShell::operator<<(std::stringstream &stream)
{
    console << stream;
    return *this;
}

RetroShell&
RetroShell::operator<<(const vspace &value)
{
    console << value;
    return *this;
}

const char *
RetroShell::text()
{
    return console.text();
}

isize
RetroShell::cursorRel()
{
    return console.cursorRel();
}

void
RetroShell::press(RSKey key, bool shift)
{
    if (shift) {

        switch(key) {

            case RSKey::TAB:

                // Cycle through the available command sets
                switch (console.getCommandSet()) {

                    case CommandSet::Commander:     console.input = "debugger"; break;
                    case CommandSet::Debugger:      console.input = "commander"; break;
                }
                console.pressReturn(false);
                return;

            default:
                break;
        }
    }

    console.press(key, shift);
}

void
RetroShell::press(char c)
{
    console.press(c);
}

void
RetroShell::press(const string &s)
{
    console.press(s);
}

void
RetroShell::setStream(std::ostream &os)
{
    console.setStream(os);
}

}
