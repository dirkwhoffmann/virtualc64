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

#include "VirtualC64.h"
#include "utl/abilities/Wakeable.h"
#include <map>
#include <mutex>

namespace vc64 {

struct SyntaxError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// The message listener
void process(const void *listener, Message msg, std::exception_ptr exception);

class Headless : utl::Wakeable {

    static const char *selfTestScript[];
    static const char *smokeTestScript[];

    // Parsed command line arguments
    std::map<string,string> keys;

    // Return code
    int returnCode = 0;

    /* Outcome of all finished jobs of the main shell (true = failed). The
     * messages arrive on the emulator thread, possibly before the main thread
     * knows the id of its job. Hence, they are recorded rather than matched.
     */
    std::map<isize,bool> finishedJobs;

    // Indicates that the script has requested a shutdown
    bool aborted = false;

    /* Indicates that the CPU has jammed. A jam pauses the emulator, which
     * halts a pending 'wait' until the emulator runs again. Hence, the
     * script would never finish.
     */
    bool jammed = false;

    // Protects the variables above
    std::mutex jobLock;

    
    //
    // Launching
    //
    
public:

    // Main entry point
    int main(int argc, char *argv[]);

private:

    // Parses the command line arguments
    void parseArguments(int argc, char *argv[]);

    // Checks all command line arguments for conistency (may throw)
    void checkArguments();

    // Runs a RetroShell script
    void runScript(const char **script);
    void runScript(const fs::path &path);
    

    //
    // Running
    //

public:
    
    // Reports size information
    void reportSize();

    // Processes an incoming message
    void process(Message msg);
};

}
