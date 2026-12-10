// -----------------------------------------------------------------------------
// This file is part of Peddle - A MOS 65xx CPU emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

#pragma once

#include "Peddle.h"
#include "SymbolTable.h"
#include <cmath>

namespace PEDDLE_NAMESPACE {

//
// Wrapper structures controlling the output format
//

// Mnemonics
struct Ins  { u8 raw; };

// Addressing modes
struct Imm  { u8 raw; };
struct Zp   { u8 raw; };
struct Zpx  { u8 raw; };
struct Zpy  { u8 raw; };
struct Abs  { u16 raw; };
struct Absx { u16 raw; };
struct Absy { u16 raw; };
struct Ind  { u16 raw; };
struct Indx { u8 raw; };
struct Indy { u8 raw; };
struct Rel  { u16 raw; };
struct Dir  { u16 raw; };

// Indentation
struct Tab { };
struct Sep { };

// Finish
struct Fin { };

class StrWriter
{

public:

    char *base;             // Start address of the destination string
    char *ptr;              // Write pointer
    const DasmNumberFormat &format;
    isize column;           // Column at which operands start (see Tab)
    const SymbolTable *symTable;

public:

    StrWriter(char *p, const DasmNumberFormat &format, isize column = 0) :
        format(format), column(column), symTable(nullptr) {

        base = ptr = p;
    };

    StrWriter(char *p, const DasmNumberFormat &format, isize column, const SymbolTable &st) :
        StrWriter(p, format, column) {

        symTable = &st;
    };

    isize length() { return isize(ptr - base); }
    void fill(isize tab) { while (ptr < base + tab) *ptr++ = ' '; }

    optional<string_view> resolveSymbol(u16 addr) {

        if (symTable) {
            if (auto symbol = symTable->symbols.seek(addr); symbol) {
                return symbol->name;
            }
        }
        return {};
    }

private:

    isize decDigits(u64 value) { return value ? 1 + (isize)log10(value) : 1; }
    isize binDigits(u64 value) { return value ? 1 + (isize)log2(value) : 1; }
    isize hexDigits(u64 value) { return (binDigits(value) + 3) / 4; }

    void sprintd(char *&s, u64 value, isize digits);
    void sprintd(char *&s, u64 value);
    void sprintx(char *&s, u64 value, isize digits, isize width = 0, char fill = 0);
    void sprintx(char *&s, u64 value);

public:

    StrWriter& operator<<(char);
    StrWriter& operator<<(const char *);
    StrWriter& operator<<(const string &);
    StrWriter& operator<<(string_view);
    StrWriter& operator<<(u8);
    StrWriter& operator<<(u16);

    StrWriter& operator<<(Ins);
    StrWriter& operator<<(Imm);
    StrWriter& operator<<(Zp);
    StrWriter& operator<<(Zpx);
    StrWriter& operator<<(Zpy);
    StrWriter& operator<<(Abs);
    StrWriter& operator<<(Absx);
    StrWriter& operator<<(Absy);
    StrWriter& operator<<(Ind);
    StrWriter& operator<<(Indx);
    StrWriter& operator<<(Indy);
    StrWriter& operator<<(Rel);
    StrWriter& operator<<(Dir);

    StrWriter& operator<<(Tab);
    StrWriter& operator<<(Sep);

    StrWriter& operator<<(Fin);
};

}
