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

#include "Cartridge.h"

namespace vc64 {

/* GMod3 (Individual Computers)
 *
 * The cartridge contains a 2, 4, 8, or 16 MB serial SPI flash chip which is
 * organized in 8 KB banks. The selected bank is visible at $8000 - $9FFF
 * (8 KB game mode).
 *
 * I/O registers:
 *
 *   $DE00 - $DE07 (write): Bank register. The written value provides bank
 *                          bits 0 - 7, the lower three address bits provide
 *                          bank bits 8 - 10. In bitbang mode, the written value
 *                          drives the flash pins instead:
 *                            Bit 6: Flash CS (active low)
 *                            Bit 5: Flash CLK
 *                            Bit 4: Flash DI
 *   $DE08 - $DE0F (write): Control register
 *                            Bit 7: Bitbang mode
 *                            Bit 6: EXROM (1 = cartridge ROM switched off)
 *                            Bit 5: Hardware vectors at $FFF8 - $FFFF
 *   $DE00 - $DE07 (read):  Bank bits 0 - 7
 *   $DE08 - $DE0F (read):  Bank bits 8 - 10
 *   $DExx (read, bitbang): Flash DO in bit 7
 */
class Gmod3 final : public Cartridge {

    CartridgeTraits traits = {

        .type       = CartridgeType::GMOD3,
        .title      = "GMod3",
    };

    virtual const CartridgeTraits &getCartridgeTraits() const override { return traits; }

    // Flash commands
    static constexpr u8 CMD_WRITE_STATUS   = 0x01;
    static constexpr u8 CMD_PAGE_PROGRAM   = 0x02;
    static constexpr u8 CMD_READ           = 0x03;
    static constexpr u8 CMD_WRITE_DISABLE  = 0x04;
    static constexpr u8 CMD_READ_STATUS    = 0x05;
    static constexpr u8 CMD_WRITE_ENABLE   = 0x06;
    static constexpr u8 CMD_FAST_READ      = 0x0B;
    static constexpr u8 CMD_SECTOR_ERASE   = 0x20;
    static constexpr u8 CMD_BLOCK_ERASE32  = 0x52;
    static constexpr u8 CMD_CHIP_ERASE     = 0x60;
    static constexpr u8 CMD_READ_ID        = 0x90;
    static constexpr u8 CMD_JEDEC_ID       = 0x9F;
    static constexpr u8 CMD_RELEASE_PD     = 0xAB;
    static constexpr u8 CMD_CHIP_ERASE2    = 0xC7;
    static constexpr u8 CMD_BLOCK_ERASE64  = 0xD8;

    // Selected bank (11 bit)
    u16 bank = 0;

    // Flash pins (as seen from the flash chip)
    bool cs = true;
    bool clk = false;
    bool din = false;
    bool dout = false;

    // Serial interface of the flash chip
    u8 shiftIn = 0;         // Input shift register
    u8 bitsIn = 0;          // Number of bits in the input shift register
    u8 shiftOut = 0;        // Output shift register
    u8 bitsOut = 0;         // Number of bits in the output shift register
    i64 bytesIn = 0;        // Number of bytes received since selection
    i64 bytesOut = 0;       // Number of bytes sent since selection

    // Command processing
    u8 command = 0;         // Command byte of the current transaction
    u32 flashAddr = 0;      // Address of the current transaction
    bool wel = false;       // Write enable latch
    u8 pageBuffer[256] = {};// Data of a pending page program command


    //
    // Initializing
    //

public:

    using Cartridge::Cartridge;

    void resetCartConfig() override;


    //
    // Methods from CoreObject
    //

private:

    void _dump(Category category, std::ostream &os) const override;


    //
    // Methods from CoreComponent
    //

public:

    Gmod3& operator= (const Gmod3& other) {

        Cartridge::operator=(other);

        CLONE(bank)
        CLONE(cs)
        CLONE(clk)
        CLONE(din)
        CLONE(dout)
        CLONE(shiftIn)
        CLONE(bitsIn)
        CLONE(shiftOut)
        CLONE(bitsOut)
        CLONE(bytesIn)
        CLONE(bytesOut)
        CLONE(command)
        CLONE(flashAddr)
        CLONE(wel)
        CLONE_ARRAY(pageBuffer)

        return *this;
    }
    virtual void clone(const Cartridge &other) override { *this = (const Gmod3 &)other; }

    template <class T>
    void serialize(T& worker)
    {
        Cartridge::operator<<(worker);

        worker

        << bank
        << cs
        << clk
        << din
        << dout
        << shiftIn
        << bitsIn
        << shiftOut
        << bitsOut
        << bytesIn
        << bytesOut
        << command
        << flashAddr
        << wel
        << pageBuffer;

    } SERIALIZERS(serialize);


    //
    // Accessing cartridge memory
    //

public:

    u8 peek(u16 addr) override;
    u8 peekRomL(u16 addr) override { return spypeekRomL(addr); }
    u8 spypeek(u16 addr) const override;
    u8 spypeekRomL(u16 addr) const override;

    u8 peekIO1(u16 addr) override;
    u8 spypeekIO1(u16 addr) const override;
    void pokeIO1(u16 addr, u8 value) override;

    void updatePeekPokeLookupTables() override;

private:

    bool bitbang() const { return control & 0x80; }
    bool exrom() const { return control & 0x40; }
    bool vectors() const { return control & 0x20; }

    // Applies the control register to the memory configuration
    void updateMode();

    // Reads from the C64 memory that is hidden by the hardware vectors
    u8 peekC64(u16 addr) const;


    //
    // Emulating the flash chip
    //

    // Returns the flash capacity in bytes
    u32 flashSize() const { return u32(numPackets) * 0x2000; }

    // Accesses a single flash byte
    u8 readFlash(u32 addr) const;
    void programFlash(u32 addr, u8 value);
    void eraseFlash(u32 addr, u32 size);

    // Updates the flash pins
    void updatePins();
    void setPins(bool newCs, bool newClk, bool newDin);

    // Processes a byte received from the C64
    void receiveByte(u8 value);

    // Returns the next byte to be sent to the C64
    u8 nextOutputByte();

    // Checks if the flash chip is sending data
    bool isSending() const;

    // Executes the command when the flash chip gets deselected
    void finishCommand();

    // Returns the status register and the flash identification bytes
    u8 status() const { return wel ? 0x02 : 0x00; }
    u8 capacityCode() const;
};

}
