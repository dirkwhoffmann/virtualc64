// -----------------------------------------------------------------------------
// This file is part of Peddle - A MOS 65xx CPU emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

#pragma once

#include "PeddleConfig.h"
#include "PeddleTypes.h"
#include "PeddleDisassembler.h"
#include "PeddleDebugger.h"
#include "SymbolTable.h"
#include "PeddleUtils.h"
#include "PeddleSerialization.h"
#include <string>

namespace PEDDLE_NAMESPACE {

/// @brief The version number of the library
namespace Version {

inline constexpr int major = 3;
inline constexpr int minor = 0;
inline constexpr int patch = 0;
inline constexpr int beta  = 1;

}

/** @brief A cycle-exact emulator of the MOS 6502, 6507, 6510 and 8502
 *
 * To use the emulator, subclass Peddle and implement the memory access
 * functions read(), write() and readDasm() (see PeddleInterface.h). The
 * optional delegates inform the application about events such as interrupts,
 * breakpoints or a halted CPU.
 *
 * ```cpp
 * class CPU : public peddle::Peddle {
 *
 *     u8 read(u16 addr) override { return mem[addr]; }
 *     void write(u16 addr, u8 val) override { mem[addr] = val; }
 *     u8 readDasm(u16 addr) const override { return mem[addr]; }
 * };
 *
 * CPU cpu;
 * cpu.setModel(CPUModel::MOS_6502);
 * cpu.hardReset();              // Starts the reset sequence
 * cpu.execute();                // Runs the reset sequence
 * cpu.execute();                // Runs the first instruction
 * ```
 *
 * The emulator is cycle-exact. Applications that need to interleave the CPU
 * with other components call executeCycle() (or phi2()) once per cycle.
 * Applications that don't, call execute() to run complete instructions.
 */
class Peddle {

    friend class Debugger;
    friend class Disassembler;
    friend class Breakpoints;
    friend class Watchpoints;
    friend class StrWriter;

    //
    // Static lookup tables
    //

protected:

    // Table storing the first microinstruction for each opcode
    static MicroInstruction actionFunc[256];

    // Table storing a textual representation for each opcode
    static const char *mnemonic[256];

    // Table storing the adressing mode for each opcode
    static AddrMode addressingMode[256];


    //
    // Configuration
    //

protected:

    /* Instance ID (to distinguish different CPU instances)
     * Peddle assigns a unique number in the constructor and doesn't use the
     * value otherwise. Applications can read it or assign their own.
     */
    isize id;

    // Emulated CPU model
    CPUModel cpuModel = CPUModel::MOS_6510;


    //
    // Subcomponents
    //

public:

    /// @brief The debugger (breakpoints, watchpoints, stepping, instruction log)
    Debugger debugger = Debugger(*this);

    /// @brief The symbol table (provides the labels for directive \%l)
    SymbolTable symbolTable = SymbolTable();

protected:

    // The disassembler (use disassemble() and setDasmStyle())
    Disassembler disassembler = Disassembler(*this);


    //
    // Internal state
    //

protected:

    // Elapsed clock cycles since power up
    i64 clock;

public:

    /// @brief Returns the number of elapsed clock cycles
    i64 getClock() const { return clock; }

    /// @brief Sets the clock
    void setClock(i64 val) { clock = val; }

protected:

    /* State flags
     * The flags mirror the debugger state (breakpoints, watchpoints,
     * instruction logging) and are maintained by the debugger. They are
     * neither cleared by a reset nor part of the snapshot.
     */
    isize flags = 0;

    // The next microinstruction to be executed
    MicroInstruction next;


    //
    // Registers
    //

protected:

    // The register set (see getRegisters() and the register accessors)
    Registers reg;


    //
    // Ports
    //

protected:

    /* Ready line (RDY)
     *
     * The variable is usually 0, indicating the RDY line is high. If the
     * variable differs from 0, the RDY line is considered low. In this case,
     * the CPU freezes on the next read (writes are unaffected). The variable
     * is a bit mask since multiple sources can drive the RDY line low. The
     * line is considered low precisely if one or more bits are set.
     */
    u8 rdyLine;

    // Cycle of the most recent rising edge of the RDY line
    i64 rdyLineUp;

    // Cycle of the most recent falling edge of the RDY line
    i64 rdyLineDown;

    /* Interrupt lines (NMI and IRQ)
     *
     * Usually, both variables equal 0, indicating the two interrupt lines are
     * high. When an external component requests an interrupt, the NMI or the
     * IRQ line is pulled low. In that case, the corresponding variable is set
     * to a positive value, indicating the interrupt source. The variables are
     * used as bit masks since both interrupt lines are driven by multiple
     * sources. The corresponding line is considered low precisely if one or
     * more bits are set.
     */
    u8 nmiLine;
    u8 irqLine;

    /* Edge detector (NMI line)
     * https://wiki.nesdev.com/w/index.php/CPU_interrupts
     * "The NMI input is connected to an edge detector. This edge detector polls
     *  the status of the NMI line during φ2 of each CPU cycle (i.e., during the
     *  second half of each cycle) and raises an internal signal if the input
     *  goes from being high during one cycle to being low during the next. The
     *  internal signal goes high during φ1 of the cycle that follows the one
     *  where the edge is detected, and stays high until the NMI has been
     *  handled."
     */
    TimeDelayed <u8,1> edgeDetector = TimeDelayed <u8,1> (&clock);

    /* Level detector of IRQ line.
     * https://wiki.nesdev.com/w/index.php/CPU_interrupts
     * "The IRQ input is connected to a level detector. If a low level is
     *  detected on the IRQ input during φ2 of a cycle, an internal signal is
     *  raised during φ1 the following cycle, remaining high for that cycle only
     *  (or put another way, remaining high as long as the IRQ input is low
     *  during the preceding cycle's φ2).
     */
    TimeDelayed <u8,1> levelDetector = TimeDelayed <u8,1> (&clock);

    /* Result of the edge detector polling operation.
     * https://wiki.nesdev.com/w/index.php/CPU_interrupts
     * "The output from the edge detector and level detector are polled at
     *  certain points to detect pending interrupts. For most instructions, this
     *  polling happens during the final cycle of the instruction, before the
     *  opcode fetch for the next instruction. If the polling operation detects
     *  that an interrupt has been asserted, the next "instruction" executed
     *  is the interrupt sequence. Many references will claim that interrupts
     *  are polled during the last cycle of an instruction, but this is true
     *  only when talking about the output from the edge and level detectors."
     */
    bool doNmi;

    /* Result of the level detector polling operation.
     * https://wiki.nesdev.com/w/index.php/CPU_interrupts
     * "If both an NMI and an IRQ are pending at the end of an instruction, the
     *  NMI will be handled and the pending status of the IRQ forgotten (though
     *  it's likely to be detected again during later polling)."
     */
    bool doIrq;


    //
    // Constructing
    //

public:

    /** @brief Creates a CPU
     *
     * The CPU emulates a 6510 by default (see setModel()). Call hardReset() before
     * running it.
     */
    Peddle();

    /// @brief Destroys the CPU
    virtual ~Peddle() = default;

    /* A CPU cannot be copied, because its subcomponents refer to it. Use
     * copyState() to transfer the state from one instance to another.
     */
    Peddle(const Peddle &) = delete;
    Peddle &operator=(const Peddle &) = delete;

    /// @brief Returns the instance ID
    isize getId() const { return id; }

    /// @brief Assigns an instance ID (Peddle doesn't use the value itself)
    void setId(isize val) { id = val; }

    /// @brief Returns the version number, e.g., "3.0b1"
    static std::string version();

    /// @brief Returns the version number together with build information
    static std::string build();


    //
    // Serializing
    //

public:

    /** @brief Serializes the internal state
     *
     * The function passes all state variables to an archive. The archive
     * only has to support bool and integer types. The CPU model is not
     * included, because it is part of the configuration. The state flags
     * are not included either. They are derived from the debugger state
     * (breakpoints, watchpoints, instruction logging), which is not part
     * of the snapshot, so they stay valid when a snapshot is restored.
     *
     * @param ar  The archive
     * @throws SnapshotError if a reading archive runs out of data
     */
    template <class A> void serialize(A &ar)
    {
        // Converts an enumeration to an integer and back
        auto enumeration = [&ar](auto &value) {

            using E = std::remove_reference_t<decltype(value)>;
            auto raw = i32(value);
            ar << raw;
            value = E(raw);
        };

        ar << clock;

        enumeration(next);

        ar

        << reg.pc
        << reg.pc0
        << reg.ir
        << reg.sp
        << reg.a
        << reg.x
        << reg.y
        << reg.adl
        << reg.adh
        << reg.idl
        << reg.d
        << reg.ovl
        << reg.sr.n
        << reg.sr.v
        << reg.sr.b
        << reg.sr.d
        << reg.sr.i
        << reg.sr.z
        << reg.sr.c
        << reg.pport.data
        << reg.pport.direction

        << rdyLine
        << rdyLineUp
        << rdyLineDown
        << nmiLine
        << irqLine;

        edgeDetector.serialize(ar);
        levelDetector.serialize(ar);

        ar

        << doNmi
        << doIrq;
    }

    /** @brief Copies the CPU model and the state of another instance
     *
     * The copied items are the CPU model and the ones passed by serialize().
     * The function can be used to clone a CPU, e.g., for implementing a
     * run-ahead feature. The debugger state (breakpoints, watchpoints, the
     * log buffer) is not copied.
     *
     * @param other  The instance to copy from
     */
    void copyState(const Peddle &other);

    /** @brief Computes a checksum of the state
     *
     * The checksum covers the items passed by serialize(). Two instances in
     * the same state have the same checksum.
     */
    u64 checksum() const;


    //
    // Initializing (PeddleInit_cpp)
    //

private:

    // Registers the instruction set
    void registerInstructions();
    void registerLegalInstructions();
    void registerIllegalInstructions();

    // Registers a single instruction
    void registerCallback(u8 opcode,
                          const char *mnemonic,
                          AddrMode mode,
                          MicroInstruction mInstr);


    //
    // Configuring the CPU
    //

public:

    /// @brief Selects the emulated CPU model
    void setModel(CPUModel cpuModel);

    /// @brief Returns the emulated CPU model
    CPUModel getModel() const { return cpuModel; }


    //
    // Querying CPU properties and the CPU state
    //

public:

    /// @brief Checks whether the CPU model has a processor port (6510 and 8502)
    bool hasProcessorPort() const;

    /// @brief Returns the address bus mask of the CPU model ($1FFF for the 6507, $FFFF otherwise)
    u16 getAddrMask() const;

protected:

    template <CPUModel C> bool hasProcessorPort() const;
    template <CPUModel C> u16 addrMask() const;

public:

    /// @brief Checks whether the next cycle fetches an opcode (i.e., starts an instruction)
    bool inFetchPhase() const { return next == fetch; }

    /** @brief Checks if the CPU is halted by a JAM instruction
     *
     * The CPU enters the halt state when it executes a JAM opcode and leaves it
     * on hardReset() or softReset(). While halted, execute() runs a single cycle per call. Always
     * false if PEDDLE_EMULATE_JAM is disabled.
     */
    bool isHalted() const {
        return PEDDLE_EMULATE_JAM && (next == JAM_2 || next == JAM_3 || next == JAM_4 || next == JAM_5);
    }

    /** @brief Continues execution at the specified address
     *
     * The current instruction (or interrupt or reset sequence) is aborted,
     * and the CPU fetches the next opcode from the specified address.
     *
     * @param addr  The address of the next instruction
     */
    void jump(u16 addr);


    //
    // Examining instructions
    //

public:

    /// @brief Returns the length of the instruction at the given address in bytes
    isize instrLength(u16 addr) const;

    /// @brief Returns the address of the instruction following the current one
    u16 getAddressOfNextInstruction() const;

protected:

    // Returns the length of an instruction with the given opcode in bytes
    isize lengthOf(u8 opcode) const;


    //
    // Running the CPU (PeddleExec_cpp)
    //

public:

    /** @brief Restores the power-up state
     *
     * All state items get their initial values. This includes the clock,
     * which is set to 0. The registers are cleared, the interrupt lines and
     * the RDY line are released, and the CPU is put into the fetch phase. The
     * configuration and the debugger are not affected. Applications usually
     * call hardReset() afterwards to run the reset sequence.
     */
    void clearState();

    /** @brief Performs a hard reset (power up)
     *
     * Restores the power-up state like clearState(), except for the clock,
     * and starts the reset sequence. The sequence takes 7 cycles, reads the
     * reset vector and leaves the stack pointer at $FD. Furthermore, the log
     * buffer of the debugger is cleared.
     *
     * The clock is not cleared. It keeps counting from its current value. Use
     * clearState() or setClock() to change it.
     */
    void hardReset();

    /** @brief Performs a soft reset (RES line)
     *
     * Emulates the release of the RES line. The current instruction is
     * aborted, and the reset sequence is started. Unlike hardReset(), the
     * function keeps the registers, the clock and the state of the interrupt
     * lines. The reset sequence performs two dummy reads at the program
     * counter and three at the stack, decreases the stack pointer by 3, sets
     * the I flag and reads the reset vector. An NMI edge that is detected
     * before the vector fetch (or during a JAM halt) is lost. On CPUs with a
     * processor port, the port pins become inputs. The function also ends a
     * JAM halt (see isHalted()).
     *
     * On the real chip, the reset sequence starts one cycle after the RES
     * line has been released. The CPU's activity while RES is low is not
     * emulated.
     */
    void softReset();

    /// @brief Same as hardReset()
    void reset() { hardReset(); }

    /** @brief Executes a single clock cycle
     *
     * The function advances the clock, calls phi1() to emulate the first
     * clock phase, and calls phi2() to emulate the second one. The clock is
     * advanced first, so both phases see the number of the current cycle.
     */
    void executeCycle();

    /// @brief Variant of executeCycle() for a fixed CPU model (saves the dispatch on the model)
    template <CPUModel C> void executeCycle();

    /** @brief Emulates the second clock phase of a cycle (o2 high)
     *
     * The CPU executes its part of the current cycle, i.e., the next
     * microinstruction. It performs the whole bus access of the cycle (it
     * doesn't model the two clock phases separately).
     *
     * This is the low-level variant of executeCycle() for applications that
     * advance the clock themselves, e.g., to update other components with the
     * new cycle number before the CPU runs. Such an application advances the
     * clock (setClock()), emulates the first clock phase on its own, and calls
     * this function. phi1() is not called.
     *
     * Example:
     * @code
     * cpu.setClock(cpu.getClock() + 1);
     * vic.updateBA();
     * cpu.phi2();
     * @endcode
     */
    void phi2();

    /// @brief Variant of phi2() for a fixed CPU model (saves the dispatch on the model)
    template <CPUModel C> void phi2();

    /** @brief Executes a single instruction
     *
     * The function runs the CPU up to the next fetch phase. If called in the
     * middle of an instruction (or an interrupt or reset sequence), it
     * completes the instruction or sequence. If the CPU is halted (see
     * isHalted()), it runs a single cycle.
     *
     * @return The number of cycles that have elapsed
     */
    i64 execute();

    /// @brief Variant of execute() for a fixed CPU model (saves the dispatch on the model)
    template <CPUModel C> i64 execute();

    /** @brief Executes instructions for a given number of cycles
     *
     * Since the CPU only stops at instruction boundaries, the number of
     * cycles that actually elapse may exceed the budget by the duration of
     * the last instruction.
     *
     * @param cycles  The cycle budget
     * @return The number of cycles that have elapsed
     */
    i64 execute(i64 cycles);

    /** @brief Executes instructions until the clock reaches a specific value
     *
     * Like execute(i64), the function may overshoot by the duration of the
     * last instruction.
     *
     * @param cycle  The target clock value
     * @return The number of cycles that have elapsed
     */
    i64 executeUntil(i64 cycle);

    /// @brief Executes cycles until the fetch phase is reached (does nothing in the fetch phase or if the CPU is halted)
    void finishInstruction();

protected:

    template <CPUModel C> void hardReset();
    template <CPUModel C> void finishInstruction();

    // Called after the last microcycle has been completed
    template <CPUModel C> void done();


    //
    // Handling interrupts and the Ready line
    //

public:

    ///@{
    /** @brief Pulls down an interrupt line or the RDY line
     *
     * Each line is driven by multiple sources. A source is identified by a
     * bit in the mask. The line is low as long as at least one source pulls
     * it down.
     *
     * @param mask  The bit(s) identifying the source(s)
     */
    void pullDownNmiLine(u8 mask);
    void pullDownIrqLine(u8 mask);
    void pullDownRdyLine(u8 mask);
    ///@}

    ///@{
    /** @brief Releases an interrupt line or the RDY line
     *  @param mask  The bit(s) identifying the source(s) (see pullDownNmiLine())
     *
     * While RDY is low, the CPU stalls in read cycles without accessing the
     * bus. Some effects depend on whether a cycle has been stalled (e.g., the
     * dummy read of a page-crossing indexed access and the unstable
     * instructions SHA, SHX, SHY and TAS). They require that RDY changes are
     * time-stamped with the cycle in which the CPU sees them first. Hence,
     * change the line in phi1(), or advance the clock yourself (setClock()),
     * change the line, and call phi2(). This is how a C64 emulator drives the
     * line (the VICII changes BA in the first clock phase of a cycle). Changes
     * made between calls of executeCycle() are time-stamped with the previous
     * cycle. The CPU stalls correctly, but the effects mentioned above don't
     * occur.
     */
    void releaseNmiLine(u8 mask);
    void releaseIrqLine(u8 mask);
    void releaseRdyLine(u8 mask);
    ///@}

    ///@{
    /// @brief Returns the sources currently pulling down a line (0 = line is high)
    u8 getNmiLine() const { return nmiLine; }
    u8 getIrqLine() const { return irqLine; }
    u8 getRdyLine() const { return rdyLine; }
    ///@}


    //
    // Accessing registers and flags
    //

public:

    ///@{
    /** @brief Returns or sets the frozen program counter
     *
     * Variable pc0 matches the value of the program counter when the CPU
     * starts to execute an instruction. In contrast to the real program
     * counter, the value isn't changed until the CPU starts to process the
     * next instruction. In other words: This value always contains the start
     * address of the currently executed command, even if some microcycles of
     * the command have already been computed.
     */
    u16 getPC0() const { return reg.pc0; }
    void setPC0(u16 val) { reg.pc0 = val; }
    ///@}

    ///@{
    /** @brief Returns or sets the program counter
     *
     * setPC() only changes the register. To continue execution at another
     * address, use jump().
     */
    u16 getPC() const { return reg.pc; }
    void setPC(u16 val) { reg.pc = val; }
    ///@}

    ///@{
    /// @brief Returns or sets the stack pointer
    u8 getSP() const { return reg.sp; }
    void setSP(u8 val) { reg.sp = val; }
    ///@}

    ///@{
    /// @brief Returns or sets the accumulator
    u8 getA() const { return reg.a; }
    void setA(u8 val) { reg.a = val; }
    ///@}

    ///@{
    /// @brief Returns or sets the X register
    u8 getX() const { return reg.x; }
    void setX(u8 val) { reg.x = val; }
    ///@}

    ///@{
    /// @brief Returns or sets the Y register
    u8 getY() const { return reg.y; }
    void setY(u8 val) { reg.y = val; }
    ///@}

    /// @brief Grants read access to the complete register set
    const Registers &getRegisters() const { return reg; }

    ///@{
    /// @brief Returns or sets a single flag of the status register
    bool getN() const { return reg.sr.n; }
    void setN(bool value) { reg.sr.n = value; }

    bool getV() const { return reg.sr.v; }
    void setV(bool value) { reg.sr.v = value; }

    bool getB() const { return reg.sr.b; }
    void setB(bool value) { reg.sr.b = value; }

    bool getD() const { return reg.sr.d; }
    void setD(bool value) { reg.sr.d = value; }

    bool getI() const { return reg.sr.i; }
    void setI(bool value) { reg.sr.i = value; }

    bool getZ() const { return reg.sr.z; }
    void setZ(bool value) { reg.sr.z = value; }

    bool getC() const { return reg.sr.c; }
    void setC(bool value) { reg.sr.c = value; }
    ///@}

    ///@{
    /** @brief Returns or sets the status register
     *
     * Bit 5 always reads as 1. Bit 4 (B) is stored like the other flags.
     */
    u8 getP() const;
    void setP(u8 p);
    ///@}

private:

    u8 getPWithClearedB() const;
    void setPWithoutB(u8 p);


    //
    // Disassembling (PeddleDisassembler.cpp)
    //

public:

    /** @brief Returns instruction metadata for a given opcode
     *
     * @param opcode  The opcode (the first byte of an instruction)
     * @return The mnemonic, the addressing mode and the length in bytes
     */
    InstrInfo getInstrInfo(u8 opcode) const;

    /// @brief Returns the visual style of the disassembler output
    const DasmStyle &getDasmStyle() const { return disassembler.getStyle(); }

    /** @brief Sets the visual style of the disassembler output
     *
     * @param style  The new style
     * @throws std::runtime_error if a number format has no prefix (nullptr)
     *         or a radix other than 10 or 16
     */
    void setDasmStyle(const DasmStyle &style);

    /** @brief Disassembles an instruction according to a format string
     *
     * The following directives are supported:
     *
     * | Directive | Output                                        |
     * |-----------|-----------------------------------------------|
     * | \%p       | Instruction address                           |
     * | \%b       | Instruction bytes                             |
     * | \%i       | Instruction                                   |
     * | \%f       | Status register flags                         |
     * | \%a       | Accumulator                                   |
     * | \%x       | X register                                    |
     * | \%y       | Y register                                    |
     * | \%s       | Stack pointer                                 |
     * | \%l       | Label of the instruction address (see symbolTable) |
     *
     * A number in front of a directive pads the output with spaces to the
     * given width. The register directives print the current register values.
     * All other characters are copied to the output.
     *
     * Addresses, instruction bytes and registers are formatted with the data
     * number format, the instruction with the instruction number format of
     * the disassembler style (see setDasmStyle()). The instruction bytes are
     * fetched with readDasm().
     *
     * Example:
     * ```cpp
     * int len;
     * std::string s = cpu.disassemble("%p: %8b %i", cpu.getPC(), &len);
     * ```
     *
     * @param fmt   The format string
     * @param addr  The address of the instruction
     * @param len   If provided, receives the length of the instruction in bytes
     * @return The formatted text
     * @throws std::runtime_error if the format string is invalid
     */
    std::string disassemble(const std::string &fmt, u16 addr, int *len = nullptr) const;

    /** @brief Disassembles an instruction in memory with a given style
     *
     * Works like the overload above, but uses the given style instead of the
     * style set with setDasmStyle(). This is useful for output that must not
     * depend on the user's settings (e.g., a machine-readable listing).
     *
     * Example:
     * ```cpp
     * std::string s = cpu.disassemble("%i", addr, DasmStyle::hex());
     * ```
     *
     * @throws std::runtime_error if the format string or the style is invalid
     */
    std::string disassemble(const std::string &fmt, u16 addr, const DasmStyle &style, int *len = nullptr) const;


    //
    // Interfacing with the memory (high-level interface)
    //

private:

    template <CPUModel C> u8 read(u16 addr);
    template <CPUModel C> u8 readZeroPage(u8 addr);
    template <CPUModel C> u8 readStack(u8 sp);

    template <CPUModel C> void readIdle(u16 addr);
    template <CPUModel C> void readZeroPageIdle(u8 addr);
    template <CPUModel C> void readStackIdle(u8 sp);

    template <CPUModel C> void write(u16 addr, u8 value);
    template <CPUModel C> void writeZeroPage(u8 addr, u8 value);
    template <CPUModel C> void writeStack(u8 sp, u8 value);

    template <CPUModel C> u16 readDasm(u16 addr) const;


    //
    // Interfacing with the application (PeddleInterface.h)
    //

#include "PeddleInterface.h"


    //
    // Operating the Arithmetical Logical Unit (ALU)
    //

private:

    void adc(u8 op);
    void adcBinary(u8 op);
    void adcBcd(u8 op);
    void sbc(u8 op);
    void sbcBinary(u8 op);
    void sbcBcd(u8 op);
    void cmp(u8 op1, u8 op2);
};

}
