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
#include "CoreObjectTypes.h"
#include "CoreError.h"
#include "utl/abilities/Loggable.h"
#include "utl/abilities/Reportable.h"

namespace CORE_NAMESPACE {

class CoreObject : public utl::Loggable, utl::Reportable {
    
protected:
    
    // Verbosity level
    static isize verbosity;
    
    
    //
    // Initializing
    //
    
public:
    
    CoreObject() = default;
    virtual ~CoreObject() = default;

    // Returns the name for this component
    virtual const char *objectName() const = 0;
    
    // Returns a textual description for this component
    virtual const char *description() const { return ""; }
    
    // Called by logging functions to produce detailed debug output
    virtual string prefix(long, const std::source_location &) const override;

    
    //
    // Reporting state
    //

protected:

    const utl::Report makeReport(isize category) const override { return {{ "Name", objectName() }}; }
    
    
    //
    // Dumping state (deprecated, will be replaced by 'Reportable' API)
    //

public:

    virtual void _dump(Category category, std::ostream &ss) const { }
    
    void dump(Category category, std::ostream &ss) const;
    void dump(Category category) const;
};

}
