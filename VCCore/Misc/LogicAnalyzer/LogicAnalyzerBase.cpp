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
#include "LogicAnalyzer.h"
#include "Emulator.h"

namespace vc64 {

void
LogicAnalyzer::_dump(Category category, std::ostream &os) const
{
    if (category == Category::Config) {

        dumpConfig(os);
    }
}

i64
LogicAnalyzer::getOption(Opt opt) const
{
    switch (opt) {

        case Opt::LA_CONNECT:

            return (i64)config.connect;

        case Opt::LA_PROBE0:
        case Opt::LA_PROBE1:
        case Opt::LA_PROBE2:
        case Opt::LA_PROBE3:

            return (i64)config.channel[long(opt) - long(Opt::LA_PROBE0)];

        case Opt::LA_ADDR0:
        case Opt::LA_ADDR1:
        case Opt::LA_ADDR2:
        case Opt::LA_ADDR3:

            return (i64)config.addr[long(opt) - long(Opt::LA_ADDR0)];

        default:
            fatalError;
    }
}

void
LogicAnalyzer::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::LA_CONNECT:

            return;

        case Opt::LA_PROBE0:
        case Opt::LA_PROBE1:
        case Opt::LA_PROBE2:
        case Opt::LA_PROBE3:

            if (!ProbeEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, ProbeEnum::keyList());
            }
            return;

        case Opt::LA_ADDR0:
        case Opt::LA_ADDR1:
        case Opt::LA_ADDR2:
        case Opt::LA_ADDR3:

            if (value < 0 || value > 0xFFFF) {
                throw CoreError(CoreError::OPT_INV_ARG, "0x0000...0xFFFF");
            }
            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
LogicAnalyzer::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    // The recorded values of a memory probe are useless if its source changes
    auto invalidate = [&](isize channel) {
        for (auto i = trace.begin(); i != trace.end(); i = trace.next(i)) {
            trace.elements[i].values[channel] = -1;
        }
    };

    switch (opt) {

        case Opt::LA_CONNECT:

            // Don't mix up old samples with new ones after reconnecting
            if (!value) trace.clear();

            config.connect = bool(value);

            // Let the run loop call record() in each cycle
            if (runLoopFlags()) c64.setFlag(RL::LOGIC_ANALYZER); else c64.clearFlag(RL::LOGIC_ANALYZER);
            break;

        case Opt::LA_PROBE0:
        case Opt::LA_PROBE1:
        case Opt::LA_PROBE2:
        case Opt::LA_PROBE3:
        {
            auto channel = long(opt) - long(Opt::LA_PROBE0);

            if (config.channel[channel] != Probe(value)) invalidate(channel);
            config.channel[channel] = Probe(value);
            break;
        }
        case Opt::LA_ADDR0:
        case Opt::LA_ADDR1:
        case Opt::LA_ADDR2:
        case Opt::LA_ADDR3:
        {
            auto channel = long(opt) - long(Opt::LA_ADDR0);

            if (config.addr[channel] != u16(value)) invalidate(channel);
            config.addr[channel] = u16(value);
            break;
        }
        default:
            fatalError;
    }

    // Show the result, even if the emulator is paused
    publish();
}

}
