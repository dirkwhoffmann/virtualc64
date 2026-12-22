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
/// @file

#pragma once

#include "BasicTypes.h"

namespace vc64 {

//
// Structures
//

/// Configuration of the audio port
typedef struct
{
    /// Channel volumes
    i64 vol[4];

    /// Channel pan factors
    i64 pan[4];

    // Master volume (left and right channel)
    i64 volL;                            ///< Master volume (left)
    i64 volR;                               ///< Master volume (right)

    /// Sample buffer capacity
    isize bufferSize;

    /// Adaptive Sample Rate enable switch
    bool asr;
}

AudioPortConfig;

/// State of the audio port
typedef struct
{
    bool isMuted;                           ///< Indicates whether the final volume is zero
}
AudioPortInfo;

/// Audio statistics
typedef struct
{
    double fillLevel;                       ///< Fill level of the output buffer (0.0 ... 1.0)
    double sampleRateCorrection;            ///< Current correction of the sample rate in Hz
    i64 bufferUnderflows;                   ///< Number of buffer underflows since power up
    i64 bufferOverflows;                    ///< Number of buffer overflows since power up
    i64 producedSamples;                    ///< Number of generated samples
    i64 idleSamples;                        ///< Number of samples produced while no audio was playing
    i64 consumedSamples;                    ///< Number of samples grabbed by the host
}
AudioPortMetrics;

}
