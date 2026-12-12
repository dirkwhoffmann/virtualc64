// -----------------------------------------------------------------------------
// This file is part of Peddle - A MOS 65xx CPU emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

/* The interface between the CPU core and the application
 *
 * This file is included inside the class body of Peddle. It declares the
 * functions the application provides: The memory access functions, which are
 * mandatory, the processor port functions, the first clock phase, and a set of
 * optional delegates that inform the application about events.
 *
 * Each function is declared once, using one of the following macros:
 *
 *   PEDDLE_REQUIRED(decl)        A function the application must implement.
 *   PEDDLE_DELEGATE(decl)        An optional delegate that does nothing by default.
 *   PEDDLE_DEFAULT(decl, body)   An optional function with a default implementation.
 *
 * If PEDDLE_VIRTUAL_API is enabled, the macros declare virtual functions and
 * the application overrides them in a subclass. Otherwise, they declare
 * ordinary member functions that the application has to define at compile time
 * (all of them, including the optional ones). The second variant avoids the
 * cost of virtual calls.
 */

#if PEDDLE_VIRTUAL_API == true
#define PEDDLE_REQUIRED(decl)       virtual decl = 0;
#define PEDDLE_DELEGATE(decl)       virtual decl { }
#define PEDDLE_DEFAULT(decl, ...)   virtual decl { __VA_ARGS__ }
#else
#define PEDDLE_REQUIRED(decl)       decl;
#define PEDDLE_DELEGATE(decl)       decl;
#define PEDDLE_DEFAULT(decl, ...)   decl;
#endif


//
// Memory access
//

protected:

/** @brief Reads a byte from memory
 *
 * The address is masked with getAddrMask(). Accesses to the processor port
 * (addresses 0 and 1 on CPUs with a port) are handled by the CPU and don't
 * reach this function.
 *
 * @param addr  The address
 * @return The value at the address
 */
PEDDLE_REQUIRED(u8 read(u16 addr))

/** @brief Writes a byte into memory
 *
 * @param addr  The address (see read())
 * @param val   The value to write
 */
PEDDLE_REQUIRED(void write(u16 addr, u8 val))

/** @brief Reads a byte from memory for disassembly purposes
 *
 * The disassembler and the debugger use this function to fetch instruction
 * bytes. It must not cause side effects (e.g., when I/O registers are read).
 *
 * @param addr  The address
 */
PEDDLE_REQUIRED(u8 readDasm(u16 addr) const)


//
// Processor port (6510 and 8502)
//

public:

///@{
/** @brief Reads the port register or the port direction register
 *
 * The port register combines the output bits (direction bit set) with the
 * bits provided by externalPortBits() (direction bit cleared).
 */
PEDDLE_DEFAULT(u8 readPort() const,
               return (reg.pport.data & reg.pport.direction) |
                      (externalPortBits() & ~reg.pport.direction);)
PEDDLE_DEFAULT(u8 readPortDir() const, return reg.pport.direction;)
///@}

///@{
/// @brief Writes the port register or the port direction register
PEDDLE_DEFAULT(void writePort(u8 val), reg.pport.data = val;)
PEDDLE_DEFAULT(void writePortDir(u8 val), reg.pport.direction = val;)
///@}

protected:

/** @brief Provides the external port bits
 *
 * These bits are visible in readPort() for all port bits that are configured
 * as inputs. The default implementation returns 0.
 */
PEDDLE_DEFAULT(u8 externalPortBits() const, return 0;)


//
// Clock phases
//

/** @brief Emulates the first clock phase of a cycle (o2 low)
 *
 * executeCycle() calls this function after advancing the clock and before
 * the CPU executes its part of the cycle (see phi2()). It emulates the
 * activity of other components in the first clock phase, e.g., a video chip
 * that accesses the bus and changes the RDY line. Line changes made here are
 * time-stamped with the current cycle, which is the order the RDY-related
 * effects require (see releaseRdyLine()).
 *
 * Note: Interrupt line changes made here are seen one cycle later than
 * changes made before calling executeCycle(), because the CPU sees changes of
 * the interrupt lines with a delay of one cycle.
 *
 * Applications that advance the clock themselves don't need this function.
 * They emulate the first clock phase on their own and call phi2() afterwards.
 */
PEDDLE_DELEGATE(void phi1())


//
// State delegates
//

/** @brief Informs the application that the reset sequence has completed
 *
 * The CPU calls this function after reading the reset vector. The next cycle
 * fetches the first opcode.
 */
PEDDLE_DELEGATE(void didResetCPU())

/** @brief Informs the application that the CPU has executed a JAM instruction
 *
 * On a real CPU, JAM halts the processor until the next reset. If
 * PEDDLE_EMULATE_JAM is enabled, Peddle halts as well (see isHalted()).
 * Otherwise, it continues with the next instruction, and the application is
 * expected to stop the emulation.
 */
PEDDLE_DELEGATE(void didHaltCPU())


//
// Interrupt delegates
//

/** @brief Informs the application that an interrupt sequence is about to start
 *
 * For IRQs and NMIs, the CPU calls this function in the first cycle of the
 * interrupt sequence. For BRK, it calls the function in the second cycle,
 * after the opcode has been fetched.
 *
 * @param source  IntSource::IRQ, IntSource::NMI, or IntSource::BRK
 */
PEDDLE_DELEGATE(void willInterrupt(IntSource source))

/** @brief Informs the application that an interrupt sequence has completed
 *
 * The CPU calls this function after reading the interrupt vector, also for
 * BRK. If an NMI takes over an IRQ or BRK sequence, the vector is the one of
 * the NMI. Hence, the source passed to willInterrupt() and the vector don't
 * always match.
 *
 * @param vector  The address of the vector ($FFFE or $FFFA)
 * @param addr    The address of the interrupt handler
 */
PEDDLE_DELEGATE(void didJumpToVector(u16 vector, u16 addr))


//
// Debugger delegates
//

/** @brief Informs the application that a breakpoint has been reached
 *
 * @param addr  The address of the breakpoint
 */
PEDDLE_DELEGATE(void didReachBreakpoint(u16 addr))

/** @brief Informs the application that a watchpoint has been reached
 *
 * @param addr  The accessed memory address
 */
PEDDLE_DELEGATE(void didReachWatchpoint(u16 addr))

/** @brief Informs the application that a soft stop has been reached
 *
 * Soft stops are set by Debugger::stepInto() and Debugger::stepOver().
 *
 * @param addr  The address of the instruction to be executed next
 */
PEDDLE_DELEGATE(void didReachSoftstop(u16 addr))

/** @brief Informs the application that an instruction has been logged
 *
 * @param entry  The new entry of the log buffer
 */
PEDDLE_DELEGATE(void didLogInstruction(const RecordedInstruction &entry))

/** @brief Informs the application about a non-sequential change of the PC
 *
 * The function is called when the program counter has been loaded with a new
 * value: by JMP, JSR, RTS, RTI, a taken branch, an interrupt, BRK, the reset
 * sequence, and jump().
 *
 * @note  Only called if the option PEDDLE_NOTIFY_PC is enabled.
 *
 * @param addr  The new program counter
 */
PEDDLE_DELEGATE(void didChangePC(u16 addr))

#undef PEDDLE_REQUIRED
#undef PEDDLE_DELEGATE
#undef PEDDLE_DEFAULT
