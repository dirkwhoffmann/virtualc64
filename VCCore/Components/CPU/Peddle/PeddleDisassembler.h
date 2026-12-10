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
 *
 * The functions working with `char` buffers are deprecated and will be removed
 * in a future version. They don't check the size of the destination buffer.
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

    /// @brief Deprecated: use Peddle::setDasmStyle()
    void setNumberFormat(DasmNumberFormat instrFormat, DasmNumberFormat dataFormat);

    /// @brief Deprecated: use Peddle::setDasmStyle()
    void setNumberFormat(DasmNumberFormat format) { setNumberFormat(format, format); }

    /// @brief Deprecated: use Peddle::setDasmStyle()
    void setIndentation(int value);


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

public:

    /// @brief Deprecated: use Peddle::disassemble()
    isize disass(char *dst, const char *fmt, u16 addr) const;
    /// @brief Deprecated: use Peddle::disassemble() together with Peddle::setDasmStyle()
    isize disass(char *dst, const char *fmt, u16 addr, const DasmStyle &style) const;
    /// @brief Deprecated: use Debugger::disassembleRecorded()
    isize disass(char *dst, const char *fmt, const RecordedInstruction &instr) const;
    /// @brief Deprecated: use Debugger::disassembleRecorded()
    isize disass(char *dst, const char *fmt, const RecordedInstruction &instr, const DasmStyle &style) const;
    /// @brief Deprecated: use Peddle::disassemble()
    isize disass(char *dst, u16 addr) const;
    /// @brief Deprecated: use Debugger::disassembleRecorded()
    isize disass(char *dst, const RecordedInstruction &instr) const;

    /// @brief Deprecated: use Peddle::disassemble()
    isize disassemble(char *str, u16 addr) const;
    /// @brief Deprecated: use Peddle::disassemble()
    isize disassemble(char *str, u16 pc, u8 byte1, u8 byte2, u8 byte3) const;
    /// @brief Deprecated: use Peddle::disassemble()
    isize disassemble(char *str, u16 pc, u8 byte1, u8 byte2, u8 byte3, const DasmStyle &style) const;

    /// @brief Deprecated: use Peddle::disassemble() with directive %f
    void disassembleFlags(char *str, u8 sr) const;
    /// @brief Deprecated: use Peddle::disassemble() with directive %f
    void disassembleFlags(char *str) const;


    //
    // Dumping memory
    //

    /** @brief Creates a textual representation for a single byte or word
     *
     * The value is formatted with the data number format of the style. The
     * destination buffer must be large enough to hold the result.
     */
    void dumpByte(char *str, u8 value) const;
    void dumpByte(char *str, u8 value, const DasmStyle &style) const;
    void dumpWord(char *str, u16 value) const;
    void dumpWord(char *str, u16 value, const DasmStyle &style) const;

    /** @brief Creates a textual representation for a sequence of bytes or words
     *
     * The values are read from memory (with readDasm()) or taken from an
     * array and separated by spaces. The destination buffer must be large
     * enough to hold the result.
     */
    void dumpBytes(char *str, u32 addr, isize cnt) const;
    void dumpBytes(char *str, u32 addr, isize cnt, const DasmStyle &style) const;
    void dumpBytes(char *str, u8 values[], isize cnt) const;
    void dumpBytes(char *str, u8 values[], isize cnt, const DasmStyle &style) const;
    void dumpWords(char *str, u32 addr, isize cnt) const;
    void dumpWords(char *str, u32 addr, isize cnt, const DasmStyle &style) const;
    void dumpWords(char *str, u16 values[], isize cnt) const;
    void dumpWords(char *str, u16 values[], isize cnt, const DasmStyle &style) const;


    //
    // Disassembling larger code sections
    //

    /// @brief Deprecated: use Debugger::disassembleRange()
    void disassembleRange(std::ostream &os, u16 addr, isize count) const;
    /// @brief Deprecated: use Debugger::disassembleRange()
    void disassembleRange(std::ostream &os, u16 addr, isize count, const DasmStyle &style) const;
    /// @brief Deprecated: use Debugger::disassembleRange()
    void disassembleRange(std::ostream &os, std::pair<u16, u16> range, isize max = 255) const;
    /// @brief Deprecated: use Debugger::disassembleRange()
    void disassembleRange(std::ostream &os, std::pair<u16, u16> range, isize max, const DasmStyle &style) const;
};

}
