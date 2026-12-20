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
#include "utl/abilities/Reflectable.h"
#include "utl/abilities/Compressible.h"
#include <sys/types.h>
#include <stdint.h>

//
// Integers
//

namespace CORE_NAMESPACE {

using utl::i8;
using utl::i16;
using utl::i32;
using utl::i64;
using utl::isize;
using utl::u8;
using utl::u16;
using utl::u32;
using utl::u64;
using utl::usize;

// Types that appear in the signatures of the API
using utl::Error;
using utl::Compressor;

}


//
// Pointers
//

#include <memory>
namespace CORE_NAMESPACE { using std::unique_ptr, std::make_unique; }


//
// Strings
//

#include <string>
#include <cstring>
namespace CORE_NAMESPACE { using std::string; using std::string_view; }


//
// Data structures
//

#include <vector>
namespace CORE_NAMESPACE { using std::vector; }


//
// Optionals
//

#include <optional>
namespace CORE_NAMESPACE { using std::optional; }


//
// Filesystem
//

#include <filesystem>
namespace CORE_NAMESPACE { namespace fs = std::filesystem; }
