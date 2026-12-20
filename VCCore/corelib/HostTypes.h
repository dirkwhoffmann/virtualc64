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
#include "BasicTypes.h"

namespace CORE_NAMESPACE {

//
// Enumerations
//

/* Byte layout of a 32-bit host pixel. Same three values, in the same order,
 * as utl::TexelFormat (see GpuColor<F> in utl/types/Colors.h) -- a plain
 * static_cast moves a value from this Reflectable-paired, UI/option-facing
 * enum to the one GpuColor<F> is templated on, and back.
 */
/// Byte layout of a 32-bit host pixel
enum class TexFormat : long
{
    ABGR,                       ///< AABBGGRR
    ARGB,                       ///< AARRGGBB
    RGBA                        ///< RRGGBBAA
};

struct TexFormatEnum : utl::Reflectable<TexFormatEnum, TexFormat> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(TexFormat::RGBA);

    static const char *_key(TexFormat value)
    {
        switch (value) {

            case TexFormat::ABGR:       return "ABGR";
            case TexFormat::ARGB:       return "ARGB";
            case TexFormat::RGBA:       return "RGBA";
        }
        return "???";
    }
    static const char *help(TexFormat value)
    {
        switch (value) {

            case TexFormat::ABGR:       return "32 bit AABBGGRR";
            case TexFormat::ARGB:       return "32 bit AARRGGBB";
            case TexFormat::RGBA:       return "32 bit RRGGBBAA";
        }
        return "???";
    }
};


//
// Structures
//

/// Properties of the host machine
typedef struct
{
    /// Refresh rate of the host display
    isize refreshRate;

    /// Audio sample rate of the host computer
    isize sampleRate;

    /// Texture format
    TexFormat texFormat;

    // Framebuffer dimensions
    isize frameBufferWidth;              ///< Width of the host frame buffer (in pixels)
    isize frameBufferHeight;                ///< Height of the host frame buffer (in pixels)
}
HostConfig;

}
