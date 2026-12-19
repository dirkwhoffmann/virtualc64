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

u32
LogicAnalyzer::runLoopFlags() const
{
    return isRecording() ? RL::LOGIC_ANALYZER : 0;
}

void
LogicAnalyzer::record()
{
    auto sample = LogicAnalyzerSample {

        .frame      = i64(c64.frame),
        .vpos       = c64.scanline,
        .hpos       = c64.rasterCycle,
        .cycle      = cpu.clock
    };

    // Phase 1: Only VICII accesses the bus
    if (vic.phi1Cycle == cpu.clock) {

        sample.addrPhi1 = vic.addrBusPhi1;
        sample.dataPhi1 = vic.dataBusPhi1;
        sample.ownerPhi1 = BusOwner::VICII;
        sample.accessPhi1 = vic.accessPhi1;
        sample.typePhi1 = vic.memSrc[vic.addrBusPhi1 >> 12];
    }

    // Phase 2: VICII has priority, as it has taken the bus away from the CPU
    if (vic.phi2Cycle == cpu.clock) {

        sample.addrPhi2 = vic.addrBusPhi2;
        sample.dataPhi2 = vic.dataLatchPhi2;
        sample.owner = BusOwner::VICII;
        sample.accessPhi2 = vic.accessPhi2;
        sample.typePhi2 = vic.memSrc[vic.addrBusPhi2 >> 12];

    } else if (cpu.busCycle == cpu.clock) {

        sample.addrPhi2 = cpu.busAddr;
        sample.dataPhi2 = cpu.busData;
        sample.read = cpu.busRead;
        sample.owner = BusOwner::CPU;
        sample.typePhi2 = (cpu.busRead ? mem.peekSrc : mem.pokeTarget)[cpu.busAddr >> 12];
    }

    // Control lines
    if (cpu.getIrqLine()) sample.lines |= LA::IRQ;
    if (cpu.getNmiLine()) sample.lines |= LA::NMI;
    if (cpu.getRdyLine()) sample.lines |= LA::RDY;
    if (!vic.baLine.current()) sample.lines |= LA::BA;
    if (vic.badLine) sample.lines |= LA::BADLINE;

    for (isize i = 0; i < LA_CHANNEL_COUNT; i++) {
        if (config.channel[i] == Probe::MEMORY) sample.values[i] = mem.spypeek(config.addr[i]);
    }

    trace.put(sample);
}

string
LogicAnalyzer::symbolize(u16 addr, MemType type)
{
    static constexpr const char *vicii[0x40] = {

        "M0X", "M0Y", "M1X", "M1Y", "M2X", "M2Y", "M3X", "M3Y",
        "M4X", "M4Y", "M5X", "M5Y", "M6X", "M6Y", "M7X", "M7Y",
        "MSBX", "CTRL1", "RASTER", "LPX", "LPY", "SPREN", "CTRL2", "SPRYEX",
        "MEMPTR", "IRQFLG", "IRQEN", "SPRPRI", "SPRMC", "SPRXEX", "SPRSPR", "SPRBG",
        "BORDER", "BG0", "BG1", "BG2", "BG3", "SPRMC0", "SPRMC1", "SPR0C",
        "SPR1C", "SPR2C", "SPR3C", "SPR4C", "SPR5C", "SPR6C", "SPR7C"
    };
    static constexpr const char *sid[0x20] = {

        "FREQLO1", "FREQHI1", "PWLO1", "PWHI1", "CTRL1", "AD1", "SR1",
        "FREQLO2", "FREQHI2", "PWLO2", "PWHI2", "CTRL2", "AD2", "SR2",
        "FREQLO3", "FREQHI3", "PWLO3", "PWHI3", "CTRL3", "AD3", "SR3",
        "FCLO", "FCHI", "RESFIL", "MODVOL", "POTX", "POTY", "OSC3", "ENV3"
    };

    switch (type) {

        case MemType::IO:

            // The registers repeat throughout the address space of the chips
            switch ((addr >> 8) & 0xF) {

                case 0x0: case 0x1: case 0x2: case 0x3:

                    return vicii[addr & 0x3F] ? vicii[addr & 0x3F] : "VICII";

                case 0x4: case 0x5: case 0x6: case 0x7:

                    return sid[addr & 0x1F] ? sid[addr & 0x1F] : "SID";

                case 0x8: case 0x9: case 0xA: case 0xB:

                    return "COLOR";

                case 0xC:

                    return string("CIA1 ") + CIARegEnum::key(CIAReg(addr & 0xF));

                case 0xD:

                    return string("CIA2 ") + CIARegEnum::key(CIAReg(addr & 0xF));

                case 0xE:

                    return "IO1";

                default:

                    return "IO2";
            }

        case MemType::PP:

            // Apart from the processor port, the first page is RAM
            return addr >= 2 ? "RAM" : addr ? "PORT" : "DDR";

        case MemType::NONE:

            return "OPEN";

        default:

            return MemoryTypeEnum::key(type);
    }
}

i16
LogicAnalyzer::extract(Probe probe, const LogicAnalyzerSample &sample)
{
    auto is = [&](u8 signal) -> i16 { return (sample.lines & signal) ? 1 : 0; };

    switch (probe) {

        case Probe::IRQ:        return is(LA::IRQ);
        case Probe::NMI:        return is(LA::NMI);
        case Probe::RDY:        return is(LA::RDY);
        case Probe::BA:         return is(LA::BA);
        case Probe::AEC:        return sample.owner != BusOwner::VICII;
        case Probe::BADLINE:    return is(LA::BADLINE);
        case Probe::RW:         return sample.owner == BusOwner::CPU ? i16(sample.read) : i16(1);

        default:
            return -1;
    }
}

void
LogicAnalyzer::endFrame()
{
    if (isRecording()) publish();
}

void
LogicAnalyzer::publish()
{
    {   SYNCHRONIZED

        stable.clear();
        for (auto i = trace.begin(); i != trace.end(); i = trace.next(i)) {

            auto &sample = stable.emplace_back(trace.elements[i]);

            for (isize c = 0; c < LA_CHANNEL_COUNT; c++) {
                if (config.channel[c] != Probe::MEMORY) sample.values[c] = extract(config.channel[c], sample);
            }
        }
    }
}

std::vector<LogicAnalyzerSample>
LogicAnalyzer::getTrace() const
{
    {   SYNCHRONIZED

        return stable;
    }
}

void
LogicAnalyzer::clear()
{
    trace.clear();
    publish();
}

void
LogicAnalyzer::_didReset(bool hard)
{
    clear();
}

void
LogicAnalyzer::_didLoad()
{
    // The recorded samples belong to another state
    clear();
}

void
LogicAnalyzer::_pause()
{
    // Show everything up to the cycle the emulator has stopped at
    publish();
}

}
