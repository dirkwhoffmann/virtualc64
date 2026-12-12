/// -----------------------------------------------------------------------------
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
#include "MemoryDebugger.h"
#include "CRTFile.h"
#include "MediaError.h"
#include "C64.h"
#include "utl/abilities/Dumpable.h"

namespace vc64 {

namespace {

// Reads a range of memory without side effects. If no memory type is given,
// the bytes are read from where the CPU would find them.
utl::Dumpable::DataProvider
provider(const Memory &mem, u16 addr, isize bytes, optional<MemType> src = { })
{
    return [&mem, addr, bytes, src](isize offset, isize n) -> optional<isize> {

        isize value = 0;

        while (n-- > 0) {

            if (offset >= bytes) return {};
            u16 a = u16(addr + offset++);
            value = value << 8 | (src ? mem.spypeek(a, *src) : mem.spypeek(a));
        }
        return value;
    };
}

// Dumps a single line of memory. Returns the number of consumed bytes.
isize
dumpLine(const Memory &mem, std::ostream &os, u16 addr, const string &fmt, isize bytes)
{
    utl::Dumpable::dump(os, { .base = 16, .uppercase = true }, fmt, provider(mem, addr, bytes), 0, addr);
    return bytes;
}

// Returns a format string with one directive for each group of 'sz' bytes
string
numberFormat(isize bytes, isize sz, bool unmapped)
{
    isize group = (sz == 2 || sz == 4) ? sz : 1;
    string unit = group == 4 ? "%l " : group == 2 ? "%w " : "%b ";

    // Unmapped memory is shown as '--', no matter which number system is used
    if (unmapped) unit = string(2 * group, '-') + " ";

    string result;
    for (isize i = 0; i < bytes / group; i++) result += unit;
    return result;
}

string
numberDump(const Memory &mem, MemType src, u16 addr, isize bytes, isize sz, isize base)
{
    assert(sz == 1 || bytes % sz == 0);

    auto fmt = numberFormat(bytes, sz, src == MemType::NONE);
    if (src == MemType::NONE) return fmt;

    std::stringstream ss;
    utl::Dumpable::dump(ss, { .base = base, .uppercase = true, .pad = '0' }, fmt, provider(mem, addr, bytes, src));
    return ss.str();
}

string
repeat(const string &unit, isize count, const string &delim = "")
{
    string result;
    for (isize i = 0; i < count; i++) result += (i ? delim : "") + unit;
    return result;
}

}

string
MemoryDebugger::ascDump(MemType src, u16 addr, isize bytes) const
{
    // Unmapped memory has no text representation
    if (src == MemType::NONE) return "";

    string fmt;
    for (isize i = 0; i < bytes; i++) fmt += "%c";

    // Only a part of the character set is shown as it is
    auto printable = [](int c) { return (c >= 32 && c <= 57) || (c >= 65 && c <= 90); };

    std::stringstream ss;
    utl::Dumpable::dump(ss, { .base = 16, .printable = printable }, fmt, provider(mem, addr, bytes, src));
    return ss.str();
}

string
MemoryDebugger::hexDump(MemType src, u16 addr, isize bytes, isize sz) const
{
    return numberDump(mem, src, addr, bytes, sz, 16);
}

string
MemoryDebugger::decDump(MemType src, u16 addr, isize bytes, isize sz) const
{
    return numberDump(mem, src, addr, bytes, sz, 10);
}

string
MemoryDebugger::memDump(MemType src, u16 addr, isize bytes, isize sz) const
{
    return hexDump(src, addr, bytes, sz) + "  " + ascDump(src, addr, bytes);
}

isize
MemoryDebugger::ascDump(std::ostream &os, u16 addr, isize lines)
{
    current = addr;

    for (isize i = 0; i < lines; i++) {

        current += (u16)dumpLine(mem, os, current, "%4p: " + repeat("%c", 64) + "\n", 64);
    }

    return isize(current - addr);
}

isize
MemoryDebugger::hexDump(std::ostream &os, u16 addr, isize lines)
{
    current = addr;

    for (isize i = 0; i < lines; i++) {

        current += (u16)dumpLine(mem, os, current, "%4p: " + repeat("%b", 16, " ") + "\n", 16);
    }

    return isize(current - addr);
}

isize
MemoryDebugger::memDump(std::ostream &os, u16 addr, isize lines)
{
    current = addr;

    for (isize i = 0; i < lines; i++) {

        current += (u16)dumpLine(mem, os, current, "%4p: " + repeat("%b", 16, " ") + "  " + repeat("%c", 16) + "\n", 16);
    }

    return isize(current - addr);
}

isize
MemoryDebugger::memSearch(const string &pattern, u16 addr)
{
    if (isize length = isize(pattern.length()); length > 0) {

        for (isize i = addr; i < 0xFFFF; i++) {

            for (isize j = 0;; j++) {

                // Get a byte from memory
                auto val = mem.spypeek(u16(i + j));

                // Stop searching if we find a mismatch
                if (val != u8(pattern[j])) break;

                // Return true if all values have matched
                if (j == length - 1) { current = u16(i); return i; }
            }
        }
    }

    return -1;
}

void
MemoryDebugger::write(u16 addr, u8 val, isize repeats)
{
    for (isize i = 0; i < repeats && addr + i <= 0xFFFF; i++) {

        mem.poke(u16(addr + i), u8(val));
    }

    current = u16(addr + repeats);
}

void 
MemoryDebugger::copy(u16 src, u16 dst, isize cnt)
{
    if (src < dst) {

        for (isize i = cnt - 1; i >= 0; i--)
            mem.poke(u16(dst + i), mem.spypeek(u16(src + i)));

    } else {

        for (isize i = 0; i <= cnt - 1; i++)
            mem.poke(u16(dst + i), mem.spypeek(u16(src + i)));
    }
}

void
MemoryDebugger::load(std::istream& is, u16 addr)
{
    for (;; addr++) {

        auto val = is.get();
        if (val == EOF) return;

        mem.poke(addr, u8(val), MemType::RAM);
        
        if (addr == 0xFFFF) break;
    }
}

void
MemoryDebugger::load(fs::path &path, u16 addr)
{
    std::ifstream stream(path, std::ifstream::binary);
    if (!stream.is_open()) throw IOError(IOError::FILE_NOT_FOUND, path);

    load(stream, addr);
}

void
MemoryDebugger::save(std::ostream &os, u16 addr, isize count)
{
    for (isize i = 0; i < count; i++) {

        u16 a = u16(addr + i);
        auto val = mem.peek(a, MemType::RAM);
        os.put(val);

        if (a == 0xFFFF) break;
    }
}

void
MemoryDebugger::save(fs::path &path, u16 addr, isize count)
{
    std::ofstream stream(path, std::ifstream::binary);
    if (!stream.is_open()) throw IOError(IOError::FILE_CANT_CREATE, path);

    save(stream, addr, count);
}

void
MemoryDebugger::saveCRT(const fs::path &path)
{
    // The program begins at the standard address and ends at VARTAB
    const isize start = 0x0801;
    const isize end = LO_HI(mem.ram[0x2D], mem.ram[0x2E]);

    // Without a program, BASIC has zeroed out the first line pointer
    if (end <= start + 2 || (!mem.ram[start] && !mem.ram[start + 1])) {
        throw MediaError(MediaError::CRT_NO_PROGRAM);
    }

    auto name = path.stem().string();
    CRTFile::makeWithProgram(mem.ram + start, end - start, u16(start), name)->writeToFile(path);
}

void
MemoryDebugger::convertNumeric(std::ostream &os, u8 value) const
{
    using namespace utl;

    os << std::setw(10) << std::right << std::setfill(' ') << dec(value) << " | ";
    os << hex(value) << " | ";
    os << bin(value) << " | ";
    os << str(value);
}

void
MemoryDebugger::convertNumeric(std::ostream &os, u16 value) const
{
    using namespace utl;

    os << std::setw(10) << std::right << std::setfill(' ') << dec(value) << " | ";
    os << hex(value) << " | ";
    os << bin(value) << " | ";
    os << str(value);
}

void
MemoryDebugger::convertNumeric(std::ostream &os, u32 value) const
{
    using namespace utl;

    os << std::setw(10) << std::right << std::setfill(' ') << dec(value) << " | ";
    os << hex(value) << " | ";
    os << bin(value) << " | ";
    os << str(value);
}

void
MemoryDebugger::convertNumeric(std::ostream &os, string s) const
{
    u8 bytes[4];

    bytes[0] = s.length() >= 4 ? (u8)s[s.length() - 4] : 0;
    bytes[1] = s.length() >= 3 ? (u8)s[s.length() - 3] : 0;
    bytes[2] = s.length() >= 2 ? (u8)s[s.length() - 2] : 0;
    bytes[3] = s.length() >= 1 ? (u8)s[s.length() - 1] : 0;

    convertNumeric(os, u32(HI_HI_LO_LO(bytes[0], bytes[1], bytes[2], bytes[3])));
}

}
