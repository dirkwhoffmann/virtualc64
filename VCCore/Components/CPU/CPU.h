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

#include "CPUTypes.h"
#include "Peddle.h"
#include "CmdQueue.h"
#include "SubComponent.h"

using namespace vc64::peddle;

namespace vc64 {

class CPU final : public SubComponent, public Peddle {

    friend class C64;

    Descriptions descriptions = {{

        .type           = Class::CPU,
        .name           = "CPU",
        .description    = "Central Processing Unit",
        .shell          = "cpu"
    }};

    Options options = {

        Opt::DASM_NUMBERS
    };

    // Current configuration
    CPUConfig config = { };

    // The address of the most recently reached breakpoint (-1 if none)
    i32 breakpointPC = -1;

    // The PC of the instruction that hit the most recent watchpoint (-1 if none)
    i32 watchpointPC = -1;
    
public:

    // Peddle keeps the clock and the registers protected
    using Peddle::clock;
    using Peddle::reg;

    /* Latches for the logic analyzer. They keep the latest bus access of the
     * CPU and the cycle it happened in. Accesses to the processor port ($00,
     * $01) are not latched, as they don't go through read() and write().
     */
    u16 busAddr = 0;
    u8 busData = 0;
    bool busRead = true;
    i64 busCycle = -1;

    /* Processor port
     *
     * Clock cycles when floating pins reach zero. Bit 3, 6, and 7 of the
     * processor port need special attention. When the direction of these bits
     * changes from output to input, there will be no external signal driving
     * them. As a result, these bits will be in a floating state and act as
     * capacitors. They will discharge slowly and eventually reach zero. These
     * variables are used to indicate when the zero level is reached. All three
     * variables are queried in externalPortBits() and comply to the following
     * rules:
     *
     *    dischargeCycleBit > current cycle => bit reads as 1
     *                                         (if configured as input)
     *    otherwise                         => bit reads as 0
     *                                         (if configured as input)
     */
    i64 dischargeCycleBit3;
    i64 dischargeCycleBit6;
    i64 dischargeCycleBit7;

    /* Discharging times for bit 3, 6, and 7 as seen in other emulators. In
     * reality, the discharge delay depend on both CPU temperature and how
     * long the output was 1 befor the bit became an input.
     */
    static constexpr i64 dischargeCyclesVICE = 350000;
    static constexpr i64 dischargeCyclesHOXS = 246312;


    //
    // Methods
    //
    
public:
    
    CPU(C64& ref);
    CPU(CPUModel cpuModel, C64& ref);

    bool isC64CPU() const { return cpuModel == CPUModel::MOS_6510; }
    bool isDriveCPU() const { return cpuModel == CPUModel::MOS_6502; }

    void setID(isize id) { this->id = id; }

    CPU& operator= (const CPU& other) {

        copyState(other);

        CLONE(dischargeCycleBit3)
        CLONE(dischargeCycleBit6)
        CLONE(dischargeCycleBit7)

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    template <class T>
    void serialize(T& worker)
    {
        // A soft reset keeps the state (see _didReset())
        if (isSoftResetter(worker)) return;

        Peddle::serialize(worker);

        worker

        << dischargeCycleBit3
        << dischargeCycleBit6
        << dischargeCycleBit7;

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:
    
    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _didReset(bool hard) override;
    void _trackOn() override;
    void _trackOff() override;


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<CPUInfo> info = utl::Backed<CPUInfo>([this] { return cacheInfo(); });

    CPUInfo cacheInfo() const;


    //
    // Methods from Configurable
    //

public:

    const CPUConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;

    // Returns the current disassembler style with another number format
    DasmStyle dasmStyle(DasmNumbers numbers) const;
    

    //
    // Methods from Peddle
    //

public:

    virtual u8 read(u16 addr) override;
    virtual void write(u16 addr, u8 val) override;
    virtual u8 readDasm(u16 addr) const override;

    virtual void writePort(u8 val) override;
    virtual void writePortDir(u8 val) override;

    // Updates the discharge cycles when the port direction changes
    void updateDischargeCycles(u8 direction);
    virtual u8 externalPortBits() const override;

    virtual void didResetCPU() override;
    virtual void didHaltCPU() override;
    virtual void willInterrupt(IntSource source) override;
    virtual void didJumpToVector(u16 vector, u16 addr) override;
    virtual void didReachBreakpoint(u16 addr) override;
    virtual void didReachWatchpoint(u16 addr) override;
    virtual void didReachSoftstop(u16 addr) override;


    //
    // Changing state
    //

    // Continues program execution at the specified address
    void jump(u16 addr);


    //
    // Interpreting processor port bits
    //

public:
    
    bool getLoram() const { return readPort() & 0x1; }
    bool getHiram() const { return readPort() & 0x2; }
    bool getCharen() const { return readPort() & 0x4; }


    //
    // Processing commands
    //

public:

    // Processes a command from the command queue
    void processCommand(const Command &cmd);

private:

    // Carries out a command of type GUARD_xxx
    void processGuardCommand(const Command &cmd);

public:


    //
    // Debugging (Breakpoints)
    //

public:

    void setBreakpoint(u32 addr, isize ignores = 0);
    void moveBreakpoint(isize nr, u32 newAddr);

    void deleteBreakpoint(isize nr);
    void deleteBreakpointAt(u32 addr);
    void deleteAllBreakpoints();

    void enableBreakpoint(isize nr) { setEnableBreakpoint(nr, true); }
    void enableBreakpointAt(u32 addr) { setEnableBreakpointAt(addr, true); }
    void enableAllBreakpoints() { setEnableAllBreakpoints(true); }

    void disableBreakpoint(isize nr) { setEnableBreakpoint(nr, false); }
    void disableBreakpointAt(u32 addr) { setEnableBreakpointAt(addr, false); }
    void disableAllBreakpoints() { setEnableAllBreakpoints(false); }

    void toggleBreakpoint(isize nr);

private:

    void setEnableBreakpoint(isize nr, bool value);
    void setEnableBreakpointAt(u32 addr, bool value);
    void setEnableAllBreakpoints(bool value);


    //
    // Debugging (Watchpoints)
    //

public:

    void setWatchpoint(u32 addr, isize ignores = 0);
    void moveWatchpoint(isize nr, u32 newAddr);

    void deleteWatchpoint(isize nr);
    void deleteWatchpointAt(u32 addr);
    void deleteAllWatchpoints();

    void enableWatchpoint(isize nr) { setEnableWatchpoint(nr, true); }
    void enableWatchpointAt(u32 addr) { setEnableWatchpointAt(addr, true); }
    void enableAllWatchpoints() { setEnableAllWatchpoints(true); }

    void disableWatchpoint(isize nr) { setEnableWatchpoint(nr, false); }
    void disableWatchpointAt(u32 addr) { setEnableWatchpointAt(addr, false); }
    void disableAllWatchpoints() { setEnableAllWatchpoints(false); }

    void toggleWatchpoint(isize nr);

private:

    void setEnableWatchpoint(isize nr, bool value);
    void setEnableWatchpointAt(u32 addr, bool value);
    void setEnableAllWatchpoints(bool value);
};

}
