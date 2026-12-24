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

#include "CoreComponent.h"
#include "CoreComponentTypes.h"
#include "Configurable.h"
#include "CoreError.h"
#include "EmulatorTypes.h"

namespace vc64 {

/* Adds configuration options to a core component. This is the base class of
 * all components of the emulator.
 */
class ConfigurableComponent : public CoreComponent, public Configurable {

public:

    // Reference to the emulator this instance belongs to
    class Emulator &emulator;


    //
    // Initializers
    //

public:

    ConfigurableComponent(Emulator& ref, isize id = 0);


    //
    // Configuring
    //

public:

    // Initializes all configuration items with their default values
    virtual void resetConfig();

    /* Initializes all configuration items with their factory values
     *
     * Unlike resetConfig(), the user's defaults are ignored. Components that
     * exportConfig() skips for the same exclusion list are left alone.
     */
    void resetConfigToFactory(std::vector<Class> exclude = {});

    // Returns the target component for a given configuration option
    Configurable *routeOption(Opt opt, isize objid);

    // Returns the fallback value for a config option
    i64 getFallback(Opt opt) const override;


    //
    // Exporting
    //

public:

    // Exports the current configuration as a script
    void exportConfig(const fs::path &path, bool diff = false, std::vector<Class> exclude = {}) const;
    virtual void exportConfig(std::ostream &ss, bool diff = false, std::vector<Class> exclude = {}) const;

    // Checks whether exportConfig() writes the options of this component
    bool exportsConfig(const std::vector<Class> &exclude) const;

    // Exports only those options that differ from the default config
    void exportDiff(const fs::path &path, std::vector<Class> exclude = {}) const;
    void exportDiff(std::ostream &ss, std::vector<Class> exclude = {}) const;


    //
    // Working with subcomponents
    //

public:

    // Traverses the component tree and applies a function
    void configurableWalk(std::function<void(ConfigurableComponent *)> func);
};

}
