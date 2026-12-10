// -----------------------------------------------------------------------------
// This file is part of Peddle - A MOS 65xx CPU emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

#pragma once

#include "PeddleDebuggerTypes.h"
#include "Peddle.h"
#include <optional>
#include <ostream>
#include <string>
#include <utility>

namespace PEDDLE_NAMESPACE {

/** @brief A collection of breakpoints or watchpoints
 *
 * Guards are identified either by their index in the list (functions taking
 * an `nr` argument) or by the address they observe (functions ending in `At`).
 * A list never contains two guards that observe the same address. Removing a
 * guard shifts the indices of all guards that follow it.
 *
 * The list is the base class of Breakpoints and Watchpoints. Guards do not
 * stop the CPU by themselves. When one hits, the CPU calls the matching
 * delegate (didReachBreakpoint or didReachWatchpoint) and leaves it to the
 * application to react.
 */
class Guards {

    friend class Debugger;

protected:

    // Reference to the connected CPU
    class Peddle &cpu;

    // Capacity of the guards array
    isize capacity = 1;

    // Array holding all guards
    Guard *guards = new Guard[1];

    // Number of currently stored guards
    isize count = 0;

public:

    /// @brief A copy of the guard that hit most recently
    std::optional <Guard> hit;


    //
    // Constructing
    //

public:

    /// @brief Creates a guard list for a CPU
    Guards(Peddle& ref) : cpu(ref) { }

    /// @brief Destroys the guard list
    virtual ~Guards();


    //
    // Inspecting the guard list
    //

    /// @brief Returns the number of guards in the list
    isize elements() const { return count; }

    /** @brief Returns the guard with the given index
     *  @param nr  The index (0 ... elements() - 1)
     *  @return A pointer to the guard, or nullptr if the index is out of range.
     *          The pointer is invalidated when guards are added or removed.
     */
    Guard *guardNr(isize nr) const;

    /** @brief Returns the guard observing the given address
     *  @return A pointer to the guard, or nullptr if there is none.
     *          The pointer is invalidated when guards are added or removed.
     */
    Guard *guardAt(u32 addr) const;

    /** @brief Returns the address observed by the guard with the given index
     *  @return The address, or an empty value if the index is out of range
     */
    std::optional<u32> guardAddr(isize nr) const;


    //
    // Adding or removing guards
    //

    /// @brief Checks if a guard with the given index exists
    bool isSet(isize nr) const { return guardNr(nr) != nullptr; }

    /// @brief Checks if a guard observes the given address
    bool isSetAt(u32 addr) const { return guardAt(addr) != nullptr; }

    /** @brief Adds a guard that observes the given address
     *
     * The new guard is appended to the list and enabled. The call has no
     * effect if a guard for this address exists already.
     *
     * @param addr     The address to observe
     * @param ignores  The number of hits that are skipped before the guard triggers
     */
    void setAt(u32 addr, isize ignores = 0);

    /** @brief Changes the address observed by the guard with the given index
     *
     * The call has no effect if the index is out of range or if another
     * guard observes the new address already.
     */
    void replace(isize nr, u32 addr);

    /// @brief Removes the guard with the given index (no effect if it does not exist)
    void remove(isize nr);

    /// @brief Removes the guard observing the given address (no effect if it does not exist)
    void removeAt(u32 addr);

    /// @brief Removes all guards
    void removeAll() { count = 0; setNeedsCheck(false); }


    //
    // Enabling or disabling guards
    //

    /// @brief Checks if the guard with the given index exists and is enabled
    bool isEnabled(isize nr) const;

    /// @brief Checks if a guard observes the given address and is enabled
    bool isEnabledAt(u32 addr) const;

    /// @brief Checks if the guard with the given index exists and is disabled
    bool isDisabled(isize nr) const;

    /// @brief Checks if a guard observes the given address and is disabled
    bool isDisabledAt(u32 addr) const;

    /// @brief Enables the guard with the given index
    void enable(isize nr) { setEnable(nr, true); }

    /// @brief Enables the guard observing the given address
    void enableAt(u32 addr) { setEnableAt(addr, true); }

    /// @brief Enables all guards
    void enableAll() { setEnableAll(true); }

    /// @brief Disables the guard with the given index
    void disable(isize nr) { setEnable(nr, false); }

    /// @brief Disables the guard observing the given address
    void disableAt(u32 addr) { setEnableAt(addr, false); }

    /// @brief Disables all guards
    void disableAll() { setEnableAll(false); }

    /// @brief Toggles the guard with the given index
    void toggle(isize nr) { setEnable(nr, isDisabled(nr)); }

    /// @brief Toggles the guard observing the given address
    void toggleAt(u32 addr) { setEnableAt(addr, isDisabledAt(addr)); }

    /// @brief Enables or disables the guard with the given index
    void setEnable(isize nr, bool val);

    /// @brief Enables or disables the guard observing the given address
    void setEnableAt(u32 addr, bool val);

    /// @brief Enables or disables all guards
    void setEnableAll(bool val);

    /** @brief Makes the guard with the given index skip the next hits
     *  @param nr     The index of the guard
     *  @param count  The number of hits to skip
     */
    void ignore(isize nr, isize count);


    //
    // Checking guards
    //

    /** @brief Informs the CPU whether the list has to be checked
     *
     * The list calls this function whenever it becomes empty or non-empty.
     * Subclasses use it to set or clear the corresponding check flag of the
     * CPU, so that an empty list costs no time during emulation.
     */
    virtual void setNeedsCheck(bool value) { };

    /** @brief Evaluates all guards
     *
     * If a guard hits, a copy of it is stored in `hit`.
     *
     * @param addr  The accessed address
     * @return true if at least one guard hits
     */
    bool eval(u32 addr);
};

/** @brief The list of breakpoints
 *
 * A breakpoint hits when the CPU is about to execute the instruction at the
 * observed address. The CPU then calls didReachBreakpoint().
 */
class Breakpoints : public Guards {

public:

    Breakpoints(Peddle& ref) : Guards(ref) { }
    void setNeedsCheck(bool value) override;
};

/** @brief The list of watchpoints
 *
 * A watchpoint hits when the CPU reads or writes the observed address. The
 * CPU then calls didReachWatchpoint().
 */
class Watchpoints : public Guards {

public:

    Watchpoints(Peddle& ref) : Guards(ref) { }
    void setNeedsCheck(bool value) override;
};

/** @brief The debugger of the CPU
 *
 * Each CPU owns a debugger (see Peddle::debugger). It manages breakpoints and
 * watchpoints, implements single-stepping and records the most recently
 * executed instructions.
 *
 * The debugger does not stop the CPU. It reports events via delegates
 * (didReachBreakpoint, didReachWatchpoint, didReachSoftstop). A typical
 * application sets a flag in the delegate and leaves its emulation loop
 * afterwards.
 *
 * ```cpp
 * cpu.debugger.breakpoints.setAt(0xE5CD);     // Break at this address
 * cpu.debugger.enableLogging();               // Record executed instructions
 * ...
 * cpu.debugger.dumpLogBuffer(std::cout, 10);  // Print the last 10 instructions
 * ```
 */
class Debugger {

    friend class Peddle;

    // Reference to the connected CPU
    class Peddle &cpu;

public:

    /// @brief The breakpoint list
    Breakpoints breakpoints = Breakpoints(cpu);

    /// @brief The watchpoint list
    Watchpoints watchpoints = Watchpoints(cpu);

private:

    // Buffer storing logged instructions
    RecordedInstruction logBuffer[LOG_BUFFER_CAPACITY];

    /* Number of logged instructions.
     * Note: This variable counts the total number of logged instructions and
     * eventually exceeds the log buffer capacity. Use 'loggedInstruction()'
     * to obtain the number of available instructions in the log buffer.
     */
    isize logCnt = 0;

    /* Soft breakpoint for implementing single-stepping.
     * In contrast to a standard (hard) breakpoint, a soft breakpoint is
     * deleted when reached. The CPU halts if softStop matches the CPU's
     * program counter (used to implement "step over") or if softStop equals
     * UINT64_MAX (used to implement "step into"). To disable soft stopping,
     * simply set softStop to an unreachable memory location such as
     * UINT64_MAX - 1.
     */
    u64 softStop = UINT64_MAX - 1;


    //
    // Constructing
    //

public:

    /// @brief Creates a debugger for a CPU
    Debugger(Peddle& ref) : cpu(ref) { };

    /** @brief Resets the debugger
     *
     * The CPU calls this function when it is reset. The guard lists are kept,
     * only the check flags of the CPU are brought in sync with them. The log
     * buffer is cleared.
     */
    void reset();


    //
    // Working with breakpoints and watchpoints
    //

public:

    /** @brief Stops before the next instruction is executed
     *
     * Sets a soft stop that triggers immediately. After the current
     * instruction has finished, the CPU calls didReachSoftstop() before it
     * executes the next one. A soft stop is removed when it is reached.
     */
    void stepInto();

    /** @brief Stops at the instruction that follows the current one
     *
     * Sets a soft stop at the address behind the current instruction. In
     * contrast to stepInto(), subroutine calls are executed as a whole,
     * because the soft stop only triggers when the program counter reaches
     * the address behind the call. A soft stop is removed when it is reached.
     */
    void stepOver();

    /// @brief Checks whether the soft stop matches the given address (removes the soft stop if so)
    bool softstopMatches(u32 addr);

    /// @brief Checks whether a breakpoint is set at the given address
    bool breakpointMatches(u32 addr);

    /// @brief Checks whether a watchpoint observes the given address
    bool watchpointMatches(u32 addr);


    //
    // Working with the log buffer
    //

    /** @brief Turns instruction logging on
     *
     * While logging is on, the register state is recorded before each
     * instruction is executed. The log buffer is a ring buffer that holds the
     * last LOG_BUFFER_CAPACITY entries.
     */
    void enableLogging();

    /// @brief Turns instruction logging off
    void disableLogging();

    /// @brief Returns the number of logged instructions (at most LOG_BUFFER_CAPACITY)
    isize loggedInstructions() const;

    /** @brief Logs an instruction
     *
     * The CPU calls this function automatically if logging is enabled. It
     * records the current registers and the instruction bytes. Afterwards,
     * the CPU calls didLogInstruction().
     */
    void logInstruction();

    /** @brief Reads an item from the log buffer, counting from the newest entry
     *  @param n  The entry number. 0 is the most recently recorded entry.
     *            Must be smaller than loggedInstructions().
     */
    const RecordedInstruction &logEntryRel(isize n) const;

    /** @brief Reads an item from the log buffer, counting from the oldest entry
     *  @param n  The entry number. 0 is the oldest entry. Must be smaller than
     *            loggedInstructions().
     */
    const RecordedInstruction &logEntryAbs(isize n) const;

    /// @brief Returns the instruction address of a log entry (see logEntryRel())
    u16 loggedPC0Rel(isize n) const;

    /// @brief Returns the instruction address of a log entry (see logEntryAbs())
    u16 loggedPC0Abs(isize n) const;

    /// @brief Clears the log buffer
    void clearLog() { logCnt = 0; }

    /** @brief Disassembles an instruction from the log buffer
     *
     * Works like Peddle::disassemble(), but uses the instruction bytes and the
     * register values recorded when the instruction was logged.
     *
     * @param fmt  The format string (see Peddle::disassemble())
     * @param nr   The index of the log entry (0 is the oldest entry)
     * @param len  If provided, receives the length of the instruction in bytes
     * @throws std::runtime_error if the format string is invalid
     */
    std::string disassembleRecorded(const std::string &fmt, isize nr, int *len = nullptr) const;

    /** @brief Disassembles an instruction from the log buffer with a given style
     *
     * Works like the overload above, but uses the given style instead of the
     * style of the disassembler (see Peddle::setDasmStyle()).
     *
     * @throws std::runtime_error if the format string or the style is invalid
     */
    std::string disassembleRecorded(const std::string &fmt, isize nr, const DasmStyle &style, int *len = nullptr) const;

    /** @brief Prints the most recent entries of the log buffer
     *
     * The entries are printed oldest first, one per line.
     *
     * @param os     The output stream
     * @param count  The number of entries to print
     * @param fmt    The format string (see Peddle::disassemble())
     */
    void dumpLogBuffer(std::ostream &os, isize count, const std::string &fmt = "%14l %p  %f    %i") const;

    /** @brief Prints the whole log buffer
     *  @param os   The output stream
     *  @param fmt  The format string (see Peddle::disassemble())
     */
    void dumpLogBuffer(std::ostream &os, const std::string &fmt = "%14l %p  %f    %i") const;

    /// @brief Deprecated: use disassembleRecorded()
    isize disassRecorded(char *dst, const char *fmt, isize nr) const;

    /// @brief Deprecated: use disassembleRecorded() together with Peddle::setDasmStyle()
    isize disassRecorded(char *dst, const char *fmt, isize nr, const DasmStyle &style) const;


    //
    // Disassembling memory
    //

    /** @brief Disassembles a number of instructions starting at the given address
     *
     * Each instruction is printed on a line of its own. The instruction at
     * the program counter is marked with "->", and addresses with a
     * breakpoint are marked with "B" (enabled) or "b" (disabled).
     *
     * @param os     The output stream
     * @param addr   The address of the first instruction
     * @param count  The number of instructions to disassemble
     * @param fmt    The format string (see Peddle::disassemble())
     */
    void disassembleRange(std::ostream &os, u16 addr, isize count, const std::string &fmt = "%14l %p  %11b %i") const;

    /** @brief Disassembles an address range
     *
     * The markers are the same as in the overload above.
     *
     * @param os     The output stream
     * @param range  The first and the last address of the range
     * @param max    Stops after the given number of instructions
     * @param fmt    The format string (see Peddle::disassemble())
     */
    void disassembleRange(std::ostream &os, std::pair<u16, u16> range, isize max = 255, const std::string &fmt = "%14l %p  %11b %i") const;


    //
    // Changing state
    //

    /** @brief Continues program execution at the specified address
     *
     * Same as Peddle::jump().
     *
     * @param addr  The address of the next instruction
     */
    void jump(u16 addr);
};

}
