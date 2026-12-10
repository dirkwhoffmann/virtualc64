// -----------------------------------------------------------------------------
// This file is part of Peddle - A MOS 65xx CPU emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

#include "PeddleConfig.h"
#include "Peddle.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <cstring>
#include <vector>


namespace PEDDLE_NAMESPACE {

Disassembler::Disassembler(Peddle& ref) : cpu(ref)
{
}

void
Disassembler::validate(const DasmStyle &value)
{
    auto check = [&](DasmNumberFormat fmt) {

        if (fmt.prefix == nullptr) {
            throw std::runtime_error("prefix must not be NULL");
        }
        if (fmt.radix != 10 && fmt.radix != 16) {
            throw std::runtime_error("radix must be 10 or 16");
        }
    };

    check(value.instr);
    check(value.data);
}

void
Disassembler::setStyle(const DasmStyle &value)
{
    validate(value);
    style = value;
}

std::string
Disassembler::format(const std::string &fmt, const RecordedInstruction &instr, const DasmStyle &style) const
{
    std::string result;

    for (usize i = 0; i < fmt.size(); i++) {

        if (fmt[i] != '%') { result += fmt[i]; continue; }

        // Parse the optional width
        isize tab = 0;
        while (++i < fmt.size() && fmt[i] >= '0' && fmt[i] <= '9') {
            tab = 10 * tab + (fmt[i] - '0');
        }
        if (i == fmt.size()) {
            throw std::runtime_error("Incomplete directive in format string '" + fmt + "'");
        }

        // Allocate a buffer that is large enough for a single directive
        isize labelLen = 0;
        if (fmt[i] == 'l') {
            if (auto label = cpu.symbolTable.symbols.seek(instr.pc); label) {
                labelLen = (isize)label->name.length();
            }
        }
        isize prefixLen = (isize)(strlen(style.instr.prefix) + strlen(style.data.prefix));
        std::vector<char> buffer(usize(128 + tab + style.tab + labelLen + 4 * prefixLen));
        char *dst = buffer.data();
        isize len = 0;

        switch (fmt[i]) {

            case 'l': // Label

                len = disassL(instr.pc, dst, tab, style);
                break;

            case 'p': // Program counter (instruction address)

                len = disass16(instr.pc, dst, tab, style);
                break;

            case 'a': // Accumulator

                len = disass8(instr.a, dst, tab, style);
                break;

            case 'x': // X register

                len = disass8(instr.x, dst, tab, style);
                break;

            case 'y': // Y register

                len = disass8(instr.y, dst, tab, style);
                break;

            case 's': // Stack pointer

                len = disass8(instr.sp, dst, tab, style);
                break;

            case 'b': // Instruction bytes (1 - 3)

                len = disassB(instr.byte1, instr.byte2, instr.byte3, dst, tab, style);
                break;

            case 'i': // Disassembled instruction

                len = disassI(instr.pc, instr.byte1, instr.byte2, instr.byte3, dst, tab, style);
                break;

            case 'f': // Flags

                len = disassF(instr.flags, dst, tab);
                break;

            default:
                throw std::runtime_error(std::string("Invalid directive '%") + fmt[i] +
                                         "' in format string '" + fmt + "'");
        }

        result.append(dst, usize(len));
    }

    return result;
}

isize
Disassembler::disass8(u8 value, char *dst, isize tab, const DasmStyle &style) const
{
    StrWriter writer(dst, style.data);

    writer << value;
    writer.fill(tab);

    return writer.length();
}

isize
Disassembler::disass16(u16 value, char *dst, isize tab, const DasmStyle &style) const
{
    StrWriter writer(dst, style.data);

    writer << value;
    writer.fill(tab);

    return writer.length();
}

isize
Disassembler::disassB(u8 byte1, u8 byte2, u8 byte3, char *dst, isize tab, const DasmStyle &style) const
{
    StrWriter writer(dst, style.data);

    auto count = cpu.lengthOf(byte1);

    writer << byte1;
    if (count > 1) writer << ' ' << byte2;
    if (count > 2) writer << ' ' << byte3;
    writer.fill(tab);

    return writer.length();
}

isize
Disassembler::disassI(u16 addr, u8 byte1, u8 byte2, u8 byte3, char *dst, isize tab, const DasmStyle &style) const
{
    StrWriter writer(dst, style.instr, style.tab, cpu.symbolTable);

    // Write mnemonic
    writer << Ins { byte1 };

    // Write operand
    switch (cpu.addressingMode[byte1]) {

        case AddrMode::ADDR_IMMEDIATE:    writer << Tab{} << Imm  { byte2 }; break;
        case AddrMode::ADDR_ZERO_PAGE:    writer << Tab{} << Zp   { byte2 }; break;
        case AddrMode::ADDR_ZERO_PAGE_X:  writer << Tab{} << Zpx  { byte2 }; break;
        case AddrMode::ADDR_ZERO_PAGE_Y:  writer << Tab{} << Zpy  { byte2 }; break;
        case AddrMode::ADDR_ABSOLUTE:     writer << Tab{} << Abs  { LO_HI(byte2, byte3) }; break;
        case AddrMode::ADDR_ABSOLUTE_X:   writer << Tab{} << Absx { LO_HI(byte2, byte3) }; break;
        case AddrMode::ADDR_ABSOLUTE_Y:   writer << Tab{} << Absy { LO_HI(byte2, byte3) }; break;
        case AddrMode::ADDR_DIRECT:       writer << Tab{} << Dir  { LO_HI(byte2, byte3) }; break;
        case AddrMode::ADDR_INDIRECT:     writer << Tab{} << Ind  { LO_HI(byte2, byte3) }; break;
        case AddrMode::ADDR_INDIRECT_X:   writer << Tab{} << Indx { byte2 }; break;
        case AddrMode::ADDR_INDIRECT_Y:   writer << Tab{} << Indy { byte2 }; break;
        case AddrMode::ADDR_RELATIVE:     writer << Tab{} << Rel  { (u16)(addr + 2 + (i8)byte2) }; break;

        default:
            break;
    }

    writer << Fin{};
    writer.fill(tab);

    return writer.length();
}

isize
Disassembler::disassF(u8 flags, char *dst, isize tab) const
{
    dst[0] = (flags & N_FLAG) ? 'N' : 'n';
    dst[1] = (flags & V_FLAG) ? 'V' : 'v';
    dst[2] = '-';
    dst[3] = (flags & B_FLAG) ? 'B' : 'b';
    dst[4] = (flags & D_FLAG) ? 'D' : 'd';
    dst[5] = (flags & I_FLAG) ? 'I' : 'i';
    dst[6] = (flags & Z_FLAG) ? 'Z' : 'z';
    dst[7] = (flags & C_FLAG) ? 'C' : 'c';

    return 8;
}

isize
Disassembler::disassL(u16 addr, char *dst, isize tab, const DasmStyle &style) const
{
    StrWriter writer(dst, style.instr, style.tab);

    if (auto label = cpu.symbolTable.symbols.seek(addr); label) {

        isize len = (isize)label->name.length();
        while (len++ < tab - 1) writer << ' ';
        writer << label->name << ":";

    } else {

        writer.fill(tab);
    }
    return writer.length();
}

//
// Peddle (disassembler front end)
//

void
Peddle::setDasmStyle(const DasmStyle &style)
{
    disassembler.setStyle(style);
}

std::string
Peddle::disassemble(const std::string &fmt, u16 addr, int *len) const
{
    return disassemble(fmt, addr, disassembler.style, len);
}

std::string
Peddle::disassemble(const std::string &fmt, u16 addr, const DasmStyle &style, int *len) const
{
    Disassembler::validate(style);

    auto instr = RecordedInstruction {

        .cycle = u64(clock),
        .byte1 = readDasm(addr),
        .byte2 = readDasm(U16_ADD(addr, 1)),
        .byte3 = readDasm(U16_ADD(addr, 2)),
        .pc = addr,
        .sp = reg.sp,
        .a = reg.a,
        .x = reg.x,
        .y = reg.y,
        .flags = getP()
    };

    if (len) *len = int(lengthOf(instr.byte1));
    return disassembler.format(fmt, instr, style);
}

}
