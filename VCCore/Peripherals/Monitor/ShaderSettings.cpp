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
#include "ShaderSettings.h"
#include "CoreError.h"
#include "MsgQueue.h"
#include "utl/io/Streams.h"
#include "utl/support/Strings.h"
#include <algorithm>
#include <iomanip>

namespace vc64 {

static bool
isWellFormed(const string &str, const char *symbols)
{
    if (str.empty() || isize(str.size()) > ShaderSettings::maxLength) return false;

    return std::all_of(str.begin(), str.end(), [&](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
               string(symbols).find(c) != string::npos;
    });
}

string
ShaderSettings::checkName(const string &name)
{
    if (!isWellFormed(name, "._")) {
        throw CoreError(CoreError::OPT_INV_ARG, "a name consisting of letters, digits, '.', and '_'");
    }
    return utl::uppercased(name);
}

void
ShaderSettings::checkValue(const string &value)
{
    if (!isWellFormed(value, "._+-")) {
        throw CoreError(CoreError::OPT_INV_ARG, "a number or an identifier");
    }
}

std::map<string, string>
ShaderSettings::get() const
{
    std::lock_guard guard(mutex);
    return settings;
}

void
ShaderSettings::set(const string &name, const string &value)
{
    auto key = checkName(name);
    checkValue(value);

    update([&](auto &settings) { settings[key] = value; });
}

void
ShaderSettings::set(const std::map<string, string> &values)
{
    std::map<string, string> checked;

    for (auto &[name, value] : values) {

        checkValue(value);
        checked[checkName(name)] = value;
    }

    update([&](auto &settings) { settings = checked; });
}

void
ShaderSettings::reset(const string &name)
{
    auto key = checkName(name);
    update([&](auto &settings) { settings.erase(key); });
}

void
ShaderSettings::reset()
{
    update([](auto &settings) { settings.clear(); });
}

void
ShaderSettings::update(std::function<void(std::map<string, string> &)> func)
{
    {   std::lock_guard guard(mutex);

        auto old = settings;
        func(settings);
        if (settings == old) return;
    }

    // Send the message without holding the lock. The listener may read the settings.
    msgQueue.put(Msg::SHADER_SETTING);
}

void
ShaderSettings::exportConfig(std::ostream &os) const
{
    auto current = get();
    if (current.empty()) return;

    os << "# Shader settings" << std::endl << std::endl;

    for (auto &[name, value] : current) {

        // RetroShell takes a leading minus sign for a flag, unless it is inside a brace group
        auto arg = value[0] == '-' ? "{" + value + "}" : value;
        os << "try { shader set " << name << " " << arg << " }" << std::endl;
    }
    os << std::endl;
}

void
ShaderSettings::dump(std::ostream &os) const
{
    auto current = get();

    if (current.empty()) os << "No shader settings" << std::endl;
    for (auto &[name, value] : current) os << utl::tab(name) << value << std::endl;
}

}
