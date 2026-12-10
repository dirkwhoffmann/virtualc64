// -----------------------------------------------------------------------------
// This file is part of Peddle - A MOS 65xx CPU emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

#pragma once

#include "PeddleTypes.h"
#include "PeddleUtils.h"
#include "StrWriter.h"
#include <string>

namespace PEDDLE_NAMESPACE {

/** @brief The disassembler of the CPU
 *
 * Each CPU owns a disassembler (see Peddle::disassembler). Applications don't
 * need to call it directly: Peddle::disassemble() disassembles an instruction
 * in memory, Debugger::disassembleRecorded() an instruction from the log
 * buffer, and Debugger::disassembleRange() a whole code section. The output
 * style is set with Peddle::setDasmStyle().
 */
class Disassembler {

    friend class Peddle;
    friend class Debugger;

    // Reference to the connected CPU
    class Peddle &cpu;

    // The style used by all functions without a style parameter
    DasmStyle style;


    //
    // Initializing
    //

public:

    /// @brief Creates a disassembler for a CPU
    Disassembler(Peddle& ref);


    //
    // Configuring
    //

    /// @brief Returns the output style
    const DasmStyle &getStyle() const { return style; }

    /** @brief Sets the output style
     *  @throws std::runtime_error if a number format has no prefix (nullptr)
     *          or a radix other than 10 or 16
     */
    void setStyle(const DasmStyle &style);

    /** @brief Checks a style
     *  @throws std::runtime_error if a number format has no prefix (nullptr)
     *          or a radix other than 10 or 16
     */
    static void validate(const DasmStyle &style);


    //
    // Running the disassembler
    //

protected:

    /* Formats an instruction according to a format string (see
     * Peddle::disassemble()). Throws std::runtime_error if the format string
     * is invalid.
     */
    std::string format(const std::string &fmt, const RecordedInstruction &instr, const DasmStyle &style) const;

private:

    isize disass8(u8 value, char *dst, isize tab, const DasmStyle &style) const;
    isize disass16(u16 value, char *dst, isize tab, const DasmStyle &style) const;
    isize disassB(u8 byte1, u8 byte2, u8 byte3, char *dst, isize tab, const DasmStyle &style) const;
    isize disassI(u16 addr, u8 byte1, u8 byte2, u8 byte3, char *dst, isize tab, const DasmStyle &style) const;
    isize disassF(u8 flags, char *dst, isize tab) const;
    isize disassL(u16 addr, char *dst, isize tab, const DasmStyle &style) const;
};

}
