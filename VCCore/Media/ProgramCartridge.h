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

#include <algorithm>
#include <bit>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

/* This file doesn't depend on any other part of the emulator, which allows
 * other applications to create cartridges without linking the core.
 */
namespace vc64 {

/* The first page of a cartridge that starts a program (see makeProgramCartridge).
 * The program follows on the next page. As the ROM is switched off at times,
 * the code copies itself to $C000 and runs there. Only official Kernal entry
 * points are used, which makes it compatible with the OpenROMs.
 */
inline constexpr std::uint8_t programLoader[] = {

    // Start vectors and signature
    0x0F, 0x80, 0x0F, 0x80,        //        .word cold, cold
    0xC3, 0xC2, 0xCD, 0x38, 0x30,  //        .byte $c3,$c2,$cd,$38,$30

    // Program location (filled in) and the original interrupt vector
    0x01, 0x08,                    // start: .word $0801
    0x34, 0x12,                    // end:   .word $1234
    0x00, 0x00,                    // old:   .word 0

    // Copy this page to RAM
    0x78,                          // cold:  sei
    0xA2, 0xFF,                    //        ldx #$ff
    0x9A,                          //        txs
    0xD8,                          //        cld
    0x8E, 0x16, 0xD0,              //        stx $d016
    0xE8,                          //        inx
    0xBD, 0x00, 0x80,              // copy:  lda $8000,x
    0x9D, 0x00, 0xC0,              //        sta $c000,x
    0xE8,                          //        inx
    0xD0, 0xF7,                    //        bne copy
    0x4C, 0x24, 0xC0,              //        jmp init+$4000

    // Switch the ROM off, hook into the interrupt handler, and start BASIC
    0xA9, 0x80,                    // init:  lda #$80
    0x8D, 0x00, 0xDE,              //        sta $de00
    0x20, 0x84, 0xFF,              //        jsr $ff84
    0x20, 0x87, 0xFF,              //        jsr $ff87
    0x20, 0x8A, 0xFF,              //        jsr $ff8a
    0x20, 0x81, 0xFF,              //        jsr $ff81
    0xAD, 0x14, 0x03,              //        lda $0314
    0x8D, 0x0D, 0xC0,              //        sta old+$4000
    0xAD, 0x15, 0x03,              //        lda $0315
    0x8D, 0x0E, 0xC0,              //        sta old+$4001
    0xA9, 0x4F,                    //        lda #<(irq+$4000)
    0x8D, 0x14, 0x03,              //        sta $0314
    0xA9, 0xC0,                    //        lda #>(irq+$4000)
    0x8D, 0x15, 0x03,              //        sta $0315
    0x58,                          //        cli
    0x6C, 0x00, 0xA0,              //        jmp ($a000)

    // Wait until the cursor blinks
    0xA5, 0xCC,                    // irq:   lda $cc
    0xD0, 0x73,                    //        bne exit
    0xAD, 0x0D, 0xC0,              //        lda old+$4000
    0x8D, 0x14, 0x03,              //        sta $0314
    0xAD, 0x0E, 0xC0,              //        lda old+$4001
    0x8D, 0x15, 0x03,              //        sta $0315

    // Copy the program, starting with the second page of bank 0
    0xA2, 0x00,                    //        ldx #$00
    0xA0, 0x00,                    //        ldy #$00
    0x8E, 0x00, 0xDE,              //        stx $de00
    0x84, 0xFB,                    //        sty $fb
    0xA9, 0x81,                    //        lda #$81
    0x85, 0xFC,                    //        sta $fc
    0xAD, 0x09, 0xC0,              //        lda start+$4000
    0x85, 0xFD,                    //        sta $fd
    0xAD, 0x0A, 0xC0,              //        lda start+$4001
    0x85, 0xFE,                    //        sta $fe
    0xB1, 0xFB,                    // loop:  lda ($fb),y
    0x91, 0xFD,                    //        sta ($fd),y
    0xE6, 0xFB,                    //        inc $fb
    0xD0, 0x10,                    //        bne dest
    0xE6, 0xFC,                    //        inc $fc
    0xA5, 0xFC,                    //        lda $fc
    0xC9, 0xA0,                    //        cmp #$a0
    0xD0, 0x08,                    //        bne dest
    0xA9, 0x80,                    //        lda #$80
    0x85, 0xFC,                    //        sta $fc
    0xE8,                          //        inx
    0x8E, 0x00, 0xDE,              //        stx $de00
    0xE6, 0xFD,                    // dest:  inc $fd
    0xD0, 0x02,                    //        bne check
    0xE6, 0xFE,                    //        inc $fe
    0xA5, 0xFD,                    // check: lda $fd
    0xCD, 0x0B, 0xC0,              //        cmp end+$4000
    0xD0, 0xDB,                    //        bne loop
    0xA5, 0xFE,                    //        lda $fe
    0xCD, 0x0C, 0xC0,              //        cmp end+$4001
    0xD0, 0xD4,                    //        bne loop

    // Switch the ROM off and set VARTAB, ARYTAB, and STREND
    0xA9, 0x80,                    //        lda #$80
    0x8D, 0x00, 0xDE,              //        sta $de00
    0xA5, 0xFD,                    //        lda $fd
    0xA6, 0xFE,                    //        ldx $fe
    0x85, 0x2D,                    //        sta $2d
    0x86, 0x2E,                    //        stx $2e
    0x85, 0x2F,                    //        sta $2f
    0x86, 0x30,                    //        stx $30
    0x85, 0x31,                    //        sta $31
    0x86, 0x32,                    //        stx $32

    // Type RUN
    0xA2, 0x03,                    //        ldx #$03
    0xBD, 0xC9, 0xC0,              // type:  lda run+$4000,x
    0x9D, 0x77, 0x02,              //        sta $0277,x
    0xCA,                          //        dex
    0x10, 0xF7,                    //        bpl type
    0xA9, 0x04,                    //        lda #$04
    0x85, 0xC6,                    //        sta $c6
    0x6C, 0x0D, 0xC0,              // exit:  jmp (old+$4000)
    0x52, 0x55, 0x4E, 0x0D,        // run:   .byte $52,$55,$4e,$0d
};

/* Creates a Magic Desk cartridge (CRT file) that starts a program. The C64
 * boots as usual. When BASIC waits for input, the cartridge copies the program
 * to 'addr', switches itself off, and types RUN. Hence, the program must be
 * located at the start of the BASIC memory and end below $A000. Otherwise, the
 * result is empty.
 */
inline std::vector<std::uint8_t>
makeProgramCartridge(std::span<const std::uint8_t> program, std::uint16_t addr, const std::string &name)
{
    constexpr std::size_t pageSize = 0x100;
    constexpr std::size_t bankSize = 0x2000;
    constexpr std::size_t packetSize = 0x10 + bankSize;
    static_assert(sizeof(programLoader) <= pageSize);

    auto lo = [](std::size_t value) { return std::uint8_t(value & 0xFF); };
    auto hi = [](std::size_t value) { return std::uint8_t(value >> 8); };

    const auto end = addr + program.size();
    if (program.empty() || addr != 0x0801 || end > 0xA000) return {};

    // Assemble the ROM (32 KB, 64 KB, ...)
    const auto romSize = std::max(4 * bankSize, std::bit_ceil(pageSize + program.size()));
    std::vector<std::uint8_t> rom(romSize, 0xFF);

    std::copy(std::begin(programLoader), std::end(programLoader), rom.begin());
    std::copy(program.begin(), program.end(), rom.begin() + pageSize);

    rom[0x09] = lo(addr);
    rom[0x0A] = hi(addr);
    rom[0x0B] = lo(end);
    rom[0x0C] = hi(end);

    // Write the file header
    const auto banks = romSize / bankSize;
    std::vector<std::uint8_t> crt(0x40 + banks * packetSize, 0);

    std::copy_n("C64 CARTRIDGE   ", 16, crt.begin());
    crt[0x13] = 0x40;                               // Header size
    crt[0x14] = 0x01;                               // Version 1.0
    crt[0x17] = 19;                                 // Hardware type (Magic Desk)
    crt[0x18] = 0;                                  // Exrom line
    crt[0x19] = 1;                                  // Game line

    std::transform(name.begin(), name.begin() + std::min(name.size(), std::size_t(31)), crt.begin() + 0x20,
                   [](unsigned char c) { return std::uint8_t(std::toupper(c)); });

    // Write the chip packets
    for (std::size_t i = 0; i < banks; i++) {

        auto *p = crt.data() + 0x40 + i * packetSize;

        std::copy_n("CHIP", 4, p);
        p[0x6] = hi(packetSize);
        p[0x7] = lo(packetSize);
        p[0xB] = lo(i);                             // Bank number
        p[0xC] = 0x80;                              // Load address
        p[0xE] = hi(bankSize);
        std::copy_n(rom.data() + i * bankSize, bankSize, p + 0x10);
    }

    return crt;
}

}
