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
#include "Gmod3.h"
#include "C64.h"

namespace vc64 {

// Hardware vectors (NMI = $0008, RESET = $800C, IRQ = $000C)
static constexpr u8 hwVectors[8] = { 0x08, 0x00, 0x08, 0x00, 0x0C, 0x80, 0x0C, 0x00 };

void
Gmod3::resetCartConfig()
{
    control = 0;
    bank = 0;
    cs = true;
    clk = din = dout = false;
    wel = false;

    updateMode();
}

void
Gmod3::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    Cartridge::_dump(category, os);

    if (category == Category::State) {

        os << std::endl;

        os << tab("Bank");
        os << dec(bank) << std::endl;
        os << tab("Control");
        os << hex(control) << std::endl;
        os << tab("Bitbang mode");
        os << bol(bitbang()) << std::endl;
        os << tab("Hardware vectors");
        os << bol(vectors()) << std::endl;
        os << tab("Flash size");
        os << dec(flashSize() / 1024) << " KB" << std::endl;
        os << tab("Flash pins (CS CLK DI DO)");
        os << int(cs) << " " << int(clk) << " " << int(din) << " " << int(dout) << std::endl;
        os << tab("Flash command");
        os << hex(command) << std::endl;
        os << tab("Flash address");
        os << hex(flashAddr) << std::endl;
        os << tab("Write enable latch");
        os << bol(wel) << std::endl;
    }
}

void
Gmod3::updateMode()
{
    // EXROM = 1 switches the cartridge ROM off
    expansionPort.setCartridgeMode(exrom() ? CRTMode::OFF : CRTMode::MODE8K);
    updatePins();
}

void
Gmod3::updatePeekPokeLookupTables()
{
    // Route reads from $F000 - $FFFF through the cartridge if vectors are on
    if (vectors() && !exrom()) mem.peekSrc[0xF] = MemType::CRTHI;
}

u8
Gmod3::peekC64(u16 addr) const
{
    // Determine what the C64 would see in 8 KB game mode
    u8 index = (cpu.readPort() & 0x07) | 0x08;
    return mem.bankMap[index][addr >> 12] == MemType::KERNAL ? mem.rom[addr] : mem.ram[addr];
}

u8
Gmod3::peek(u16 addr)
{
    return spypeek(addr);
}

u8
Gmod3::spypeek(u16 addr) const
{
    if (isROMLaddr(addr)) return spypeekRomL(addr & 0x1FFF);
    if (addr >= 0xFFF8) return hwVectors[addr & 7];
    return peekC64(addr);
}

u8
Gmod3::spypeekRomL(u16 addr) const
{
    return readFlash(u32(bank) << 13 | addr);
}

u8
Gmod3::peekIO1(u16 addr)
{
    return spypeekIO1(addr);
}

u8
Gmod3::spypeekIO1(u16 addr) const
{
    // In bitbang mode, all addresses return the flash data output in bit 7
    if (bitbang()) return (!cs && dout) ? 0x80 : 0x00;

    switch (addr & 0xFF) {

        case 0x00: case 0x01: case 0x02: case 0x03:
        case 0x04: case 0x05: case 0x06: case 0x07:

            return u8(bank);

        case 0x08: case 0x09: case 0x0A: case 0x0B:
        case 0x0C: case 0x0D: case 0x0E: case 0x0F:

            return u8(bank >> 8) & 0x07;

        default:

            return 0;
    }
}

void
Gmod3::pokeIO1(u16 addr, u8 value)
{
    switch (addr & 0xFF) {

        case 0x00: case 0x01: case 0x02: case 0x03:
        case 0x04: case 0x05: case 0x06: case 0x07:

            // The bank register also drives the flash pins in bitbang mode
            bank = u16(value | (addr & 0x07) << 8);
            updatePins();
            break;

        case 0x08: case 0x09: case 0x0A: case 0x0B:
        case 0x0C: case 0x0D: case 0x0E: case 0x0F:

            control = value & 0xE0;
            updateMode();
            break;

        default:
            break;
    }
}

u8
Gmod3::readFlash(u32 addr) const
{
    if (numPackets == 0) return 0xFF;

    addr %= flashSize();
    auto *data = romData(addr >> 13);
    return data ? data[addr & 0x1FFF] : 0xFF;
}

void
Gmod3::programFlash(u32 addr, u8 value)
{
    if (numPackets == 0) return;

    // Programming can only clear bits
    addr %= flashSize();
    if (auto *data = romData(addr >> 13)) data[addr & 0x1FFF] &= value;
}

void
Gmod3::eraseFlash(u32 addr, u32 size)
{
    if (numPackets == 0) return;

    addr %= flashSize();
    auto end = std::min(addr + size, flashSize());

    while (addr < end) {

        auto offset = addr & 0x1FFF;
        auto count = std::min(0x2000 - offset, end - addr);

        if (auto *data = romData(addr >> 13)) memset(data + offset, 0xFF, count);
        addr += count;
    }
}

u8
Gmod3::capacityCode() const
{
    // log2 of the flash size (EN25QH16 = $15, ..., EN25QH128 = $18)
    u8 result = 0x15;
    while (result < 0x18 && (u32(1) << result) < flashSize()) result++;
    return result;
}

void
Gmod3::updatePins()
{
    if (bitbang()) {
        setPins(bank & 0x40, bank & 0x20, bank & 0x10);
    } else {
        setPins(true, false, false);
    }
}

void
Gmod3::setPins(bool newCs, bool newClk, bool newDin)
{
    if (cs && !newCs) {

        // Flash gets selected: Start a new transaction
        shiftIn = bitsIn = 0;
        shiftOut = bitsOut = 0;
        bytesIn = bytesOut = 0;
        command = 0;
        flashAddr = 0;
        dout = false;
        memset(pageBuffer, 0xFF, sizeof(pageBuffer));

    } else if (!cs && newCs) {

        // Flash gets deselected: Execute the pending command
        finishCommand();
    }

    cs = newCs;
    din = newDin;

    if (!cs && !clk && newClk) {

        // Rising edge: Sample the data input
        shiftIn = u8(shiftIn << 1 | (din ? 1 : 0));
        if (++bitsIn == 8) {

            receiveByte(shiftIn);
            shiftIn = bitsIn = 0;
        }
    }

    if (!cs && clk && !newClk && isSending()) {

        // Falling edge: Shift out the next bit
        if (bitsOut == 0) {

            shiftOut = nextOutputByte();
            bitsOut = 8;
        }
        dout = shiftOut & 0x80;
        shiftOut = u8(shiftOut << 1);
        bitsOut--;
    }

    clk = newClk;
}

void
Gmod3::receiveByte(u8 value)
{
    bytesIn++;

    // The first byte is the command
    if (bytesIn == 1) { command = value; return; }

    // The next three bytes are the address (if the command has one)
    if (bytesIn <= 4) { flashAddr = (flashAddr << 8 | value) & 0xFFFFFF; return; }

    // Page program commands collect data in the page buffer
    if (command == CMD_PAGE_PROGRAM) {
        pageBuffer[(flashAddr + bytesIn - 5) & 0xFF] = value;
    }
}

bool
Gmod3::isSending() const
{
    switch (command) {

        case CMD_READ_STATUS:
        case CMD_JEDEC_ID:      return bytesIn >= 1;
        case CMD_READ:
        case CMD_READ_ID:
        case CMD_RELEASE_PD:    return bytesIn >= 4;
        case CMD_FAST_READ:     return bytesIn >= 5;

        default:
            return false;
    }
}

u8
Gmod3::nextOutputByte()
{
    auto nr = bytesOut++;
    u8 manufacturer = 0x1C;
    u8 device = u8(capacityCode() - 1);

    switch (command) {

        case CMD_READ_STATUS:   return status();
        case CMD_JEDEC_ID:      return nr == 0 ? manufacturer : nr == 1 ? 0x70 : nr == 2 ? capacityCode() : 0x00;
        case CMD_READ:
        case CMD_FAST_READ:     return readFlash(flashAddr++);
        case CMD_READ_ID:       return ((flashAddr + nr) & 1) ? device : manufacturer;
        case CMD_RELEASE_PD:    return device;

        default:
            return 0xFF;
    }
}

void
Gmod3::finishCommand()
{
    // Write and erase commands only execute if CS rises on a byte boundary
    bool aligned = bitsIn == 0;

    switch (command) {

        case CMD_WRITE_ENABLE:

            if (aligned && bytesIn == 1) wel = true;
            break;

        case CMD_WRITE_DISABLE:

            if (aligned && bytesIn == 1) wel = false;
            break;

        case CMD_WRITE_STATUS:

            // The status register bits are not emulated
            if (aligned && bytesIn >= 2) wel = false;
            break;

        case CMD_PAGE_PROGRAM:

            if (wel && aligned && bytesIn >= 5) {

                for (u32 i = 0; i < 256; i++) {
                    programFlash((flashAddr & ~0xFFu) | i, pageBuffer[i]);
                }
                wel = false;
            }
            break;

        case CMD_SECTOR_ERASE:
        case CMD_BLOCK_ERASE32:
        case CMD_BLOCK_ERASE64:

            if (wel && aligned && bytesIn == 4) {

                u32 size =
                command == CMD_SECTOR_ERASE ? 0x1000 :
                command == CMD_BLOCK_ERASE32 ? 0x8000 : 0x10000;

                eraseFlash(flashAddr & ~(size - 1), size);
                wel = false;
            }
            break;

        case CMD_CHIP_ERASE:
        case CMD_CHIP_ERASE2:

            if (wel && aligned && bytesIn == 1) {

                eraseFlash(0, flashSize());
                wel = false;
            }
            break;

        default:
            break;
    }

    command = 0;
}

}
