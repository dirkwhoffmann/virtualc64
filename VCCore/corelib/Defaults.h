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

#include "CoreConfig.h"
#include "CoreObject.h"
#include "OptionTypes.h"
#include "utl/abilities/Synchronizable.h"
#include "utl/concurrency.h"
#include <map>

namespace CORE_NAMESPACE {

class Defaults final : public CoreObject, public utl::Synchronizable {

    // The key-value storage
    std::map <string, string> values;

    /* The default values. They are kept in the key-value storage of a separate
     * instance, which is created on first use. This makes them independent of
     * the order in which static objects are initialized.
     */
    static Defaults &fallbacks();

    // Registers the default values of the emulator (see DefaultsTable.cpp)
    void registerFallbacks();
    void registerFallback(const string &key, const string &value);
    void registerFallback(Opt option, i64 value);
    void registerFallback(Opt option, i64 value, std::vector<isize> objids);


    //
    // Initializing
    //

public:

    Defaults();
    Defaults(Defaults const&) = delete;
    void operator=(Defaults const&) = delete;


    //
    // Methods from CoreObject
    //

private:

    const char *objectName() const override { return "Defaults"; }
    void _dump(Category category, std::ostream &os) const override;


    //
    // Loading and saving
    //

public:

    // Loads a properties file from disk
    void load(const fs::path &path);
    void load(std::ifstream &stream);
    void load(std::stringstream &stream);

    // Saves a properties file to disk
    void save(const fs::path &path);
    void save(std::ofstream &stream);
    void save(std::stringstream &stream);


    //
    // Reading key-value pairs
    //

public:

    // Queries a key-value pair
    string getRaw(const string &key) const;
    i64 get(const string &key) const;
    i64 get(Opt option, isize nr = 0) const;

    // Queries a fallback key-value pair
    string getFallbackRaw(const string &key) const;
    i64 getFallback(const string &key) const;
    i64 getFallback(Opt option, isize nr = 0) const;


    //
    // Writing key-value pairs
    //

    // Writes a key-value pair into the user storage
    void set(const string &key, const string &value);
    void set(Opt option, const string &value);
    void set(Opt option, const string &value, std::vector<isize> objids);
    void set(Opt option, i64 value);
    void set(Opt option, i64 value, std::vector<isize> objids);

    // Writes a key-value pair into the fallback storage
    void setFallback(const string &key, const string &value);
    void setFallback(Opt option, const string &value);
    void setFallback(Opt option, const string &value, std::vector<isize> objids);
    void setFallback(Opt option, i64 value);
    void setFallback(Opt option, i64 value, std::vector<isize> objids);


    //
    // Deleting key-value pairs
    //

    // Deletes all key-value pairs
    void remove();

    // Deletes selected key-value pairs
    void remove(const string &key);
    void remove(Opt option);
    void remove(Opt option, std::vector <isize> objids);
};

}
