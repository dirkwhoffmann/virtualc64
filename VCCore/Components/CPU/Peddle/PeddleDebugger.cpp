// -----------------------------------------------------------------------------
// This file is part of Peddle - A MOS 65xx CPU emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

#include "PeddleConfig.h"
#include "Peddle.h"
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <cassert>

namespace PEDDLE_NAMESPACE {

//
// Guard
//

bool
Guard::eval(u32 addr)
{
    if (this->addr == addr && this->enabled) {

        if (!ignore) return true;
        ignore--;
    }
    return false;
}


//
// Guards
//

Guards::~Guards()
{
    assert(guards);
    delete [] guards;
}

Guard *
Guards::guardNr(isize nr) const
{
    return nr >= 0 && nr < count ? &guards[nr] : nullptr;
}

Guard *
Guards::guardAt(u32 addr) const
{
    for (int i = 0; i < count; i++) {
        if (guards[i].addr == addr) return &guards[i];
    }

    return nullptr;
}

std::optional<u32>
Guards::guardAddr(isize nr) const
{
    if (nr >= 0 && nr < count) return guards[nr].addr;
    return { };
}

void
Guards::setAt(u32 addr, isize skip)
{
    if (isSetAt(addr)) return;

    if (count >= capacity) {

        Guard *newguards = new Guard[2 * capacity];
        for (isize i = 0; i < capacity; i++) newguards[i] = guards[i];
        delete [] guards;
        guards = newguards;
        capacity *= 2;
    }

    guards[count] = Guard { .addr = addr, .enabled = true, .ignore = skip };
    count++;
    setNeedsCheck(true);
}

void
Guards::remove(isize nr)
{
    if (nr >= 0 && nr < count) removeAt(guards[nr].addr);
}

void
Guards::removeAt(u32 addr)
{
    for (int i = 0; i < count; i++) {

        if (guards[i].addr == addr) {

            for (int j = i; j + 1 < count; j++) guards[j] = guards[j + 1];
            count--;
            break;
        }
    }
    setNeedsCheck(count != 0);
}

void
Guards::replace(isize nr, u32 addr)
{
    if (nr < 0 || nr >= count || isSetAt(addr)) return;
    guards[nr].addr = addr;
}

bool
Guards::isEnabled(isize nr) const
{
    Guard *guard = guardNr(nr);
    return guard != nullptr && guard->enabled;
}

bool
Guards::isEnabledAt(u32 addr) const
{
    Guard *guard = guardAt(addr);
    return guard != nullptr && guard->enabled;
}

bool
Guards::isDisabled(isize nr) const
{
    Guard *guard = guardNr(nr);
    return guard != nullptr && !guard->enabled;
}

bool
Guards::isDisabledAt(u32 addr) const
{
    Guard *guard = guardAt(addr);
    return guard != nullptr && !guard->enabled;
}

void
Guards::setEnable(isize nr, bool val)
{
    if (nr >= 0 && nr < count) guards[nr].enabled = val;
}

void
Guards::setEnableAt(u32 addr, bool val)
{
    Guard *guard = guardAt(addr);
    if (guard) guard->enabled = val;
}

void 
Guards::setEnableAll(bool val)
{
    Guard *guard = guardNr(0);
    for (isize i = 0; guard != nullptr; guard = guardNr(++i)) {
        guard->enabled = val;
    }
}

void
Guards::ignore(isize nr, isize count)
{
    Guard *guard = guardNr(nr);
    if (guard) guard->ignore = count;
}

bool
Guards::eval(u32 addr)
{
    for (int i = 0; i < count; i++) {

        if (guards[i].eval(addr)) {

            hit = guards[i];
            return true;
        }
    }
    return false;
}

void
Breakpoints::setNeedsCheck(bool value)
{
    if (value) {
        cpu.flags |= CPU_CHECK_BP;
    } else {
        cpu.flags &= ~CPU_CHECK_BP;
    }
}

void
Watchpoints::setNeedsCheck(bool value)
{
    if (value) {
        cpu.flags |= CPU_CHECK_WP;
    } else {
        cpu.flags &= ~CPU_CHECK_WP;
    }
}

//
// Debugger
//

void
Debugger::reset()
{
    breakpoints.setNeedsCheck(breakpoints.elements() != 0);
    watchpoints.setNeedsCheck(watchpoints.elements() != 0);
    clearLog();
}

void
Debugger::stepInto()
{
    softStop = UINT64_MAX;
    breakpoints.setNeedsCheck(true);
}

void
Debugger::stepOver()
{
    softStop = cpu.getAddressOfNextInstruction();
    breakpoints.setNeedsCheck(true);
}

bool
Debugger::softstopMatches(u32 addr)
{
    if (addr == softStop || softStop == UINT64_MAX) {

        // Soft stops are deleted when reached
        softStop = UINT64_MAX - 1;
        breakpoints.setNeedsCheck(breakpoints.elements() != 0);

        return true;
    }

    return false;
}

bool
Debugger::breakpointMatches(u32 addr)
{
    return breakpoints.eval(addr);
}

bool
Debugger::watchpointMatches(u32 addr)
{
    return watchpoints.eval(addr);
}

void
Debugger::enableLogging()
{
    cpu.flags |= CPU_LOG_INSTRUCTION;
}

void
Debugger::disableLogging()
{
    cpu.flags &= ~CPU_LOG_INSTRUCTION;
}

isize
Debugger::loggedInstructions() const
{
    return logCnt < LOG_BUFFER_CAPACITY ? logCnt : LOG_BUFFER_CAPACITY;
}

void
Debugger::logInstruction()
{
    u16 pc = cpu.getPC0();
    u8 opcode = cpu.readDasm(pc);
    isize length = cpu.getLengthOfInstruction(opcode);

    isize i = logCnt++ % LOG_BUFFER_CAPACITY;
    
    logBuffer[i].cycle = cpu.clock;
    logBuffer[i].pc = pc;
    logBuffer[i].sp = cpu.reg.sp;
    logBuffer[i].byte1 = opcode;
    logBuffer[i].byte2 = length > 1 ? cpu.readDasm(pc + 1) : 0;
    logBuffer[i].byte3 = length > 2 ? cpu.readDasm(pc + 2) : 0;
    logBuffer[i].a = cpu.reg.a;
    logBuffer[i].x = cpu.reg.x;
    logBuffer[i].y = cpu.reg.y;
    logBuffer[i].flags = cpu.getP();
}

const RecordedInstruction &
Debugger::logEntryRel(isize n) const
{
    assert(n < loggedInstructions());
    return logBuffer[(logCnt - 1 - n) % LOG_BUFFER_CAPACITY];
}

const RecordedInstruction &
Debugger::logEntryAbs(isize n) const
{
    assert(n < loggedInstructions());
    return logEntryRel(loggedInstructions() - n - 1);
}

u16
Debugger::loggedPC0Rel(isize n) const
{
    assert(n < loggedInstructions());
    return logBuffer[(logCnt - 1 - n) % LOG_BUFFER_CAPACITY].pc;
}

u16
Debugger::loggedPC0Abs(isize n) const
{
    assert(n < loggedInstructions());
    return loggedPC0Rel(loggedInstructions() - n - 1);
}

std::string
Debugger::disassembleRecorded(const std::string &fmt, isize nr, int *len) const
{
    return disassembleRecorded(fmt, nr, cpu.disassembler.style, len);
}

std::string
Debugger::disassembleRecorded(const std::string &fmt, isize nr, const DasmStyle &style, int *len) const
{
    Disassembler::validate(style);

    auto &instr = logEntryAbs(nr);

    if (len) *len = int(cpu.getLengthOfInstruction(instr.byte1));
    return cpu.disassembler.format(fmt, instr, style);
}

void
Debugger::dumpLogBuffer(std::ostream &os, isize count, const std::string &fmt) const
{
    isize num = loggedInstructions();

    for (isize i = std::max<isize>(num - count, 0); i < num; i++) {
        os << disassembleRecorded(fmt, i) << std::endl;
    }
}

void
Debugger::dumpLogBuffer(std::ostream &os, const std::string &fmt) const
{
    dumpLogBuffer(os, loggedInstructions(), fmt);
}

isize
Debugger::disassRecorded(char *dst, const char *fmt, isize nr) const
{
    RecordedInstruction instr = logEntryAbs(nr);
    
    return cpu.disassembler.disass(dst, fmt, instr);
}

isize
Debugger::disassRecorded(char *dst, const char *fmt, isize nr, const DasmStyle &style) const
{
    RecordedInstruction instr = logEntryAbs(nr);

    return cpu.disassembler.disass(dst, fmt, instr, style);
}

void
Debugger::disassembleRange(std::ostream &os, u16 addr, isize count, const std::string &fmt) const
{
    disassembleRange(os, std::pair<u16, u16>(addr, UINT16_MAX), count, fmt);
}

void
Debugger::disassembleRange(std::ostream &os, std::pair<u16, u16> range, isize max, const std::string &fmt) const
{
    u32 addr = range.first;
    int numBytes = 0;
    auto pc = cpu.getPC0();

    for (isize i = 0; i < max && addr <= range.second; i++, addr += u32(numBytes)) {

        auto line = cpu.disassemble(fmt, u16(addr), &numBytes);

        os << (addr == pc ? "->" : "  ");

        if (breakpoints.isDisabledAt(addr)) {
            os << "b";
        } else if (breakpoints.isSetAt(addr)) {
            os << "B";
        } else {
            os << " ";
        }

        os << line << std::endl;
    }
}

void
Debugger::jump(u16 addr)
{
    cpu.jump(addr);
}

}
