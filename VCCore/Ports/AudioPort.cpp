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
#include "SIDBridge.h"
#include "Emulator.h"

// This file generates the samples. All other parts are found in AudioPortBase.cpp

namespace vc64 {

void
AudioPort::generateSamples()
{
    bool muted = isMuted();

    // Send the MUTE message if needed
    if (muted != wasMuted) { msgQueue.put(Msg::MUTE, wasMuted = muted); }

    utl::AutoMutex lock(stream.mutex);

    // Check how many samples can be generated
    auto s0 = sid0.stream.count();
    auto s1 = sid1.stream.count();
    auto s2 = sid2.stream.count();
    auto s3 = sid3.stream.count();

    auto numSamples = s0;
    if (s1) numSamples = std::min(numSamples, s1);
    if (s2) numSamples = std::min(numSamples, s2);
    if (s3) numSamples = std::min(numSamples, s3);

    // Check for a buffer overflow
    if (stream.free() < numSamples) {

        handleBufferOverflow();
        numSamples = drainSources();
    }

    // Generate the samples
    bool fading = volL.isFading() || volR.isFading();

    if (sid1.isEnabled() || sid2.isEnabled() || sid3.isEnabled()) {
        fading ? mixMultiSID<true>(numSamples) : mixMultiSID<false>(numSamples);
    } else {
        fading ? mixSingleSID<true>(numSamples) : mixSingleSID<false>(numSamples);
    }
}

isize
AudioPort::drainSources()
{
    // Drain the source SID streams to prevent a secondary overflow
    auto threshold = stream.cap() / 4;
    while (sid0.stream.count() > threshold) (void) sid0.stream.read();
    while (sid1.stream.count() > threshold) (void) sid1.stream.read();
    while (sid2.stream.count() > threshold) (void) sid2.stream.read();
    while (sid3.stream.count() > threshold) (void) sid3.stream.read();

    // Recompute the number of generatable samples
    auto numSamples = sid0.stream.count();
    if (sid1.stream.count()) numSamples = std::min(numSamples, sid1.stream.count());
    if (sid2.stream.count()) numSamples = std::min(numSamples, sid2.stream.count());
    if (sid3.stream.count()) numSamples = std::min(numSamples, sid3.stream.count());

    return numSamples;
}

template <bool fading> void
AudioPort::mixSingleSID(isize numSamples)
{
    auto vol0 = vol[0];
    auto pan0 = pan[0];
    auto curL = volL.current;
    auto curR = volR.current;

    // Print some debug info
    logmsg(LOG_SID_EXEC, "volL: %f volR: %f vol0: %f pan0: %f\n", curL, curR, vol0, pan0);

    if (wasMuted) {

        // Fast path: All samples are zero
        for (isize i = 0; i < numSamples; i++) (void)sid0.stream.read();
        for (isize i = 0; i < numSamples; i++) stream.write(SamplePair { 0, 0 } );

    } else {

        // Slow path: There is something to hear
        for (isize i = 0; i < numSamples; i++) {

            // Read SID sample from ring buffer
            float ch0 = (float)sidBridge.sid0.stream.read() * vol0;

            // Compute left and right channel output
            double l = ch0 * (1 - pan0);
            double r = ch0 * pan0;

            // Modulate the master volume
            if constexpr (fading) { volL.shift(); curL = volL.current; }
            if constexpr (fading) { volR.shift(); curR = volR.current; }

            // Apply master volume
            l *= curL;
            r *= curR;

            // Prevent hearing loss
            assert(std::abs(l) < 1.0);
            assert(std::abs(r) < 1.0);

            stream.write(SamplePair { float(l), float(r) } );
        }
    }
}

template <bool fading> void
AudioPort::mixMultiSID(isize numSamples)
{
    auto vol0 = vol[0]; auto pan0 = pan[0];
    auto vol1 = vol[1]; auto pan1 = pan[1];
    auto vol2 = vol[2]; auto pan2 = pan[2];
    auto vol3 = vol[3]; auto pan3 = pan[3];
    auto curL = volL.current;
    auto curR = volR.current;

    // Print some debug info
    logmsg(LOG_SID_EXEC, "volL: %f volR: %f\n", curL, curR);
    logmsg(LOG_SID_EXEC, "vol0: %f vol1: %f vol2: %f vol3: %f\n", vol0, vol1, vol2, vol3);

    if (wasMuted) {

        // Fast path: All samples are zero
        for (isize i = 0; i < numSamples; i++) (void)sid0.stream.read();
        for (isize i = 0; i < numSamples; i++) (void)sid1.stream.read(0);
        for (isize i = 0; i < numSamples; i++) (void)sid2.stream.read(0);
        for (isize i = 0; i < numSamples; i++) (void)sid3.stream.read(0);
        for (isize i = 0; i < numSamples; i++) stream.write(SamplePair { 0, 0 } );

    } else {

        // Slow path: There is something to hear
        for (isize i = 0; i < numSamples; i++) {

            double ch0, ch1, ch2, ch3, l, r;

            ch0 = (float)sid0.stream.read()  * vol0;
            ch1 = (float)sid1.stream.read(0) * vol1;
            ch2 = (float)sid2.stream.read(0) * vol2;
            ch3 = (float)sid3.stream.read(0) * vol3;

            // Compute left and right channel output
            l = ch0 * (1 - pan0) + ch1 * (1 - pan1) + ch2 * (1 - pan2) + ch3 * (1 - pan3);
            r = ch0 * pan0 + ch1 * pan1 + ch2 * pan2 + ch3 * pan3;

            // Modulate the master volume
            if constexpr (fading) { volL.shift(); curL = volL.current; }
            if constexpr (fading) { volR.shift(); curR = volR.current; }

            // Apply master volume
            l *= curL;
            r *= curR;

            // Prevent hearing loss
            assert(abs(l) < 1.0);
            assert(abs(r) < 1.0);

            stream.write(SamplePair { float(l), float(r) } );
        }
    }
}

}
