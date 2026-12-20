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
#include "CoreObject.h"
#include <iostream>
#include <format>

namespace CORE_NAMESPACE {

isize
CoreObject::verbosity = 3;

string
CoreObject::prefix(long level, const std::source_location &loc) const
{
    const isize verbosity = 2;

    switch (verbosity) {

        case 0:  return "";
        case 1:  return std::format("{}: ", objectName());

        default:
            return std::format("{}:{}: ", objectName(), loc.line());
    }
}

void
CoreObject::dump(Category category, std::ostream &ss) const
{
    _dump(category, ss);
}

void
CoreObject::dump(Category category) const
{
    dump(category, std::cout);
}

}
