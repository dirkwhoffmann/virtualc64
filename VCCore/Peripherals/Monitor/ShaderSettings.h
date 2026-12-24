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

#include "BasicTypes.h"
#include <functional>
#include <map>
#include <mutex>

namespace vc64 {

/* Stores the settings of the shaders the GUI applies to the emulator texture
 *
 * The shaders are part of the GUI, and each shader comes with its own
 * settings. The core stores them, because they belong to the virtual machine
 * like the monitor options, but it doesn't know what they mean. All settings
 * are name-value pairs. The core only checks if they are well-formed:
 *
 *     Names    Letters, digits, '.', and '_'. Converted to upper case.
 *     Values   Letters, digits, '.', '_', '+', and '-'
 *
 * The GUI interprets the settings. It is expected to ignore unknown names and
 * to store only values that differ from their defaults.
 *
 * This class is not a core component. The settings are neither part of a
 * snapshot, nor are they needed in the run-ahead instance.
 */
class ShaderSettings {

    class MsgQueue &msgQueue;

    // The current settings
    std::map<string, string> settings;

    // The settings are accessed by the emulator thread and the GUI
    mutable std::mutex mutex;

public:

    // Maximum length of a name or a value
    static constexpr isize maxLength = 64;

    explicit ShaderSettings(MsgQueue &ref) : msgQueue(ref) { }

    // Returns all settings
    std::map<string, string> get() const;

    // Changes a single setting (throws an exception if it is malformed)
    void set(const string &name, const string &value);

    // Replaces all settings (throws an exception if one of them is malformed)
    void set(const std::map<string, string> &values);

    // Removes a single setting, or all of them
    void reset(const string &name);
    void reset();

    // Writes the RetroShell commands that recreate the settings
    void exportConfig(std::ostream &os) const;

    // Lists all settings
    void dump(std::ostream &os) const;

private:

    // Checks the syntax and returns the name in upper case
    static string checkName(const string &name);
    static void checkValue(const string &value);

    // Installs new settings and informs the GUI if something has changed
    void update(std::function<void(std::map<string, string> &)> func);
};

}
