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

#include "CoreConfig.h"
#include CORE_CONFIG
#include "Defaults.h"
#include "Emulator.h"

namespace CORE_NAMESPACE {

/* Returns the key of an option that belongs to a certain component, e.g.,
 * "SID.ENABLE1". If this is the key of another option, the key without the
 * number is returned. E.g., "XRAY.COLOR1" with number 0 must not be mixed up
 * with "XRAY.COLOR10".
 */
static string
numberedKey(Opt option, isize nr)
{
    auto key = string(OptEnum::fullKey(option));
    auto result = key + std::to_string(nr);

    for (long i = OptEnum::minVal; i <= OptEnum::maxVal; i++) {
        if (result == OptEnum::fullKey(Opt(i))) return key;
    }
    return result;
}

Defaults::Defaults()
{

}

Defaults &
Defaults::fallbacks()
{
    static Defaults defaults;

    if (defaults.values.empty()) defaults.registerFallbacks();
    return defaults;
}

void
Defaults::registerFallback(const string &key, const string &value)
{
    values[key] = value;
}

void
Defaults::registerFallback(Opt option, i64 value)
{
    registerFallback(OptEnum::fullKey(option), std::to_string(value));
}

void
Defaults::registerFallback(Opt option, i64 value, std::vector<isize> objids)
{
    for (auto &nr : objids) {
        registerFallback(numberedKey(option, nr), std::to_string(value));
    }
}

void
Defaults::_dump(Category category, std::ostream &os) const
{
    SYNCHRONIZED

    using namespace utl;
    
    for (const auto &it: fallbacks().values) {

        const string key = it.first;

        if (values.contains(key)) {

            os << tab(key);
            os << values.at(key) << std::endl;

        } else {

            os << tab(key);
            os << fallbacks().values.at(key) << " (Default)" << std::endl;
        }
    }
}

void
Defaults::load(const fs::path &path)
{
    auto fs = std::ifstream(path, std::ifstream::binary);

    if (!fs.is_open()) {
        throw IOError(IOError::FILE_NOT_FOUND, path);
    }

    logmsg(LOG_DEF, "Loading user defaults from %s...\n", path.string().c_str());
    load(fs);
}

void
Defaults::load(std::ifstream &stream)
{
    std::stringstream ss;
    ss << stream.rdbuf();

    load(ss);
}

void
Defaults::load(std::stringstream &stream)
{
    {   SYNCHRONIZED

        isize line = 0;
        isize accepted = 0;
        isize skipped = 0;
        string input;
        string section;

        logmsg(LOG_DEF, "Loading user defaults from string stream...\n");

        while(std::getline(stream, input)) {

            line++;

            // Remove white spaces
            utl::trim(input);

            // Ignore empty lines
            if (input == "") continue;

            // Ignore comments
            if (input.substr(0,1) == "#") continue;

            // Check if this line contains a section marker
            if (input.front() == '[' && input.back() == ']') {

                // Extract the section name
                section = input.substr(1, input.size() - 2);
                continue;
            }

            // Check if this line is a key-value pair
            if (auto pos = input.find("="); pos != std::string::npos) {

                auto key = input.substr(0, pos);
                auto value = input.substr(pos + 1, std::string::npos);

                // Remove white spaces
                utl::trim(key);
                utl::trim(value);

                // Assemble the key
                auto delimiter = section.empty() ? "" : ".";
                key = section + delimiter + key;

                // Check if the key is a known key
                if (!fallbacks().values.contains(key)) {

                    logmsg(LOG_WARN, "Ignoring invalid key %s = %s\n", key.c_str(), value.c_str());
                    skipped++;
                    continue;
                }

                // Add the key-value pair
                values[key] = value;
                accepted++;
                continue;
            }

            throw CoreError(CoreError::SYNTAX, line);
        }

        if (accepted || skipped) {
            logmsg(LOG_DEF, "%td keys accepted, %td ignored\n", accepted, skipped);
        }
    }
}

void
Defaults::save(const fs::path &path)
{
    auto fs = std::ofstream(path, std::ofstream::binary);

    if (!fs.is_open()) {
        throw IOError(IOError::FILE_CANT_WRITE);
    }

    save(fs);
}

void
Defaults::save(std::ofstream &stream)
{
    std::stringstream ss;
    save(ss);

    stream << ss.rdbuf();
}

void
Defaults::save(std::stringstream &stream)
{
    {   SYNCHRONIZED

        logmsg(LOG_DEF, "Saving user defaults...\n");

        std::map <string, std::map <string, string>> groups;

        // Write header
        stream << "# " << CORE_PRODUCT << " " << CORE_MACHINE::build() << std::endl;
        stream << "# " << CORE_HOMEPAGE << std::endl;
        stream << std::endl;

        // Iterate through all known keys
        for (const auto &it: fallbacks().values) {

            auto key = it.first;
            auto value = getRaw(key);

            // Check if the key belongs to a group
            if (auto pos = key.find('.'); pos == std::string::npos) {

                // Write ungrouped keys immediately
                stream << key << "=" << value << std::endl;

            } else {

                // Save the key temporarily
                auto prefix = key.substr(0, pos);
                auto suffix = key.substr(pos + 1, string::npos);
                groups[prefix][suffix] = value;
            }
        }

        // Write all groups
        for (const auto &[group, values]: groups) {

            stream << std::endl << "[" << group << "]" << std::endl;

            for (const auto &[key, value]: values) {

                stream << key << "=" << value << std::endl;
            }
        }
    }
}

string
Defaults::getRaw(const string &key) const
{
    SYNCHRONIZED

    if (values.contains(key)) return values.at(key);
    if (fallbacks().values.contains(key)) return fallbacks().values.at(key);

    throw CoreError(CoreError::INVALID_KEY, key);
}

i64
Defaults::get(const string &key) const
{
    auto value = getRaw(key);

    try {

        return i64(std::stoll(value));

    } catch (...) {

        logmsg(LOG_WARN, "Can't parse value %s\n", key.c_str());
        return 0;
    }
}

i64
Defaults::get(Opt option, isize nr) const
{
    try {

        return get(numberedKey(option, nr));

    } catch (...) {

        return get(string(OptEnum::fullKey(option)));
    }
}

string
Defaults::getFallbackRaw(const string &key) const
{
    SYNCHRONIZED

    if (fallbacks().values.contains(key)) return fallbacks().values.at(key);

    throw CoreError(CoreError::INVALID_KEY, key);
}

i64
Defaults::getFallback(const string &key) const
{
    auto value = getFallbackRaw(key);

    try {

        return i64(std::stoll(value));

    } catch (...) {

        logmsg(LOG_WARN, "Can't parse value %s\n", key.c_str());
        return 0;
    }
}

i64
Defaults::getFallback(Opt option, isize nr) const
{
    try {

        return getFallback(numberedKey(option, nr));

    } catch (...) {

        return getFallback(string(OptEnum::fullKey(option)));
    }
}

void
Defaults::set(const string &key, const string &value)
{
    {   SYNCHRONIZED

        logmsg(LOG_DEF, "%s = %s\n", key.c_str(), value.c_str());

        if (!fallbacks().values.contains(key)) {

            logmsg(LOG_WARN, "Invalid key: %s\n", key.c_str());
            assert(false);
            throw CoreError(CoreError::INVALID_KEY, key);
        }

        values[key] = value;
    }
}

void
Defaults::set(Opt option, const string &value)
{
    set(OptEnum::fullKey(option), value);
}

void
Defaults::set(Opt option, const string &value, std::vector <isize> objids)
{
    for (auto &nr : objids) {
        set(numberedKey(option, nr), value);
    }
}

void
Defaults::set(Opt option, i64 value)
{
    set(option, std::to_string(value));
}

void
Defaults::set(Opt option, i64 value, std::vector <isize> objids)
{
    set(option, std::to_string(value), objids);
}

void
Defaults::setFallback(const string &key, const string &value)
{
    {   SYNCHRONIZED

        logmsg(LOG_DEF, "Fallback: %s = %s\n", key.c_str(), value.c_str());
        fallbacks().values[key] = value;
    }
}

void
Defaults::setFallback(Opt option, const string &value)
{
    setFallback(OptEnum::fullKey(option), value);
}

void
Defaults::setFallback(Opt option, const string &value, std::vector <isize> objids)
{
    for (auto &nr : objids) {
        setFallback(numberedKey(option, nr), value);
    }
}

void
Defaults::setFallback(Opt option, i64 value)
{
    setFallback(option, std::to_string(value));
}

void
Defaults::setFallback(Opt option, i64 value, std::vector <isize> objids)
{
    setFallback(option, std::to_string(value), objids);
}

void
Defaults::remove()
{
    {   SYNCHRONIZED

        values.clear();
    }
}

void
Defaults::remove(const string &key)
{
    {   SYNCHRONIZED

        if (!fallbacks().values.contains(key)) {

            logmsg(LOG_WARN, "Invalid key: %s\n", key.c_str());
            assert(false);
            throw CoreError(CoreError::INVALID_KEY, key);
        }
        if (values.contains(key)) {
            values.erase(key);
        }
    }
}

void
Defaults::remove(Opt option)
{
    remove(string(OptEnum::fullKey(option)));
}

void
Defaults::remove(Opt option, std::vector <isize> nrs)
{
    for (auto &nr : nrs) {
        remove(numberedKey(option, nr));
    }
}

}
