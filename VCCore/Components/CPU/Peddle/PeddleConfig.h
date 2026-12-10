// -----------------------------------------------------------------------------
// This file is part of Peddle - A MOS 65xx CPU emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

#pragma once

#include "vcconfig.h"

/* Namespace
 *
 * All symbols of the library are placed in this namespace. Applications that
 * link two copies of Peddle (e.g., different versions) can give each copy a
 * namespace of its own.
 */
#ifndef PEDDLE_NAMESPACE
#define PEDDLE_NAMESPACE peddle
#endif

/* Idle memory accesses
 *
 * The 65xx CPU is designed to perform a memory access in every clock cycle.
 * The access also takes place when the CPU is busy with an internal operation.
 * In these cases, the access is not necessary for the CPU, and the result of
 * the operation is discarded. However, the result of an idle access can cause
 * side effects, e.g., when a memory-mapped I/O register is read or written.
 * To capture such side effects, emulation of idle accesses must be enabled.
 *
 * Enable to improve accuracy, disable to gain speed.
 */
#ifndef PEDDLE_EMULATE_IDLE_ACCESSES
#define PEDDLE_EMULATE_IDLE_ACCESSES true
#endif

/* Watchpoint support
 *
 * By setting a watchpoint, the emulator can be asked to monitor certain memory
 * locations and signal the client when one of these locations is accessed.
 * However, checking for watchpoints requires a fair amount of processing time,
 * since a check must be performed prior to each memory operation. If watchpoint
 * support is not needed, these checks can be omitted by setting this option to
 * false.
 *
 * Enable to perform watchpoint checks, disable to gain speed.
 */
#ifndef PEDDLE_ENABLE_WATCHPOINTS
#define PEDDLE_ENABLE_WATCHPOINTS true
#endif

/* JAM halt
 *
 * The undocumented JAM opcodes (e.g., $02) freeze a real 6502. After two
 * transitional cycles, the CPU reads address $FFFF in every cycle. Interrupts
 * are ignored, and only a reset brings the CPU back to life. When this option
 * is enabled, Peddle emulates this behavior: The CPU stays halted until
 * hardReset() or softReset() is called, isHalted() returns true, and execute()
 * runs a single cycle per call. When disabled, Peddle informs the application
 * with didHaltCPU() and continues with the next instruction, leaving it to the
 * application to stop the emulation.
 *
 * Enable to improve accuracy, disable to let the application handle JAM.
 */
#ifndef PEDDLE_EMULATE_JAM
#define PEDDLE_EMULATE_JAM true
#endif

/* Virtual interface
 *
 * The CPU calls functions of the application to access memory and to report
 * events (see PeddleInterface.h). When this option is enabled, these functions
 * are virtual and the application overrides them in a subclass. When disabled,
 * they are ordinary member functions that the application has to define. This
 * avoids the cost of virtual function calls.
 *
 * Enable to adhere to the standard OOP paradigm, disable to gain speed.
 */
#ifndef PEDDLE_VIRTUAL_API
#define PEDDLE_VIRTUAL_API true
#endif

/* Memory API
 *
 * Peddle offers two interfaces to interact with the connected memory. The
 * "simple" API requires only a very few functions to be implemented, namely:
 *
 *       read : Reads a byte from memory
 *      write : Writes a byte to memory
 *   readDasm : Reads a byte without causing side-effects
 *
 * In this mode, the higher-level API, which is used inside the instruction
 * handlers, is synthesized automatically. Alternatively, Peddle offers you
 * to implement the high-level API by yourself. This is done, e.g., by
 * VirtualC64 to speed up emulation.
 *
 * Enable to simplify usage, disable to gain speed.
 */
#ifndef PEDDLE_SIMPLE_MEMORY_API
#define PEDDLE_SIMPLE_MEMORY_API true
#endif

/* Program counter notification
 *
 * When this option is enabled, the CPU calls didChangePC() whenever the
 * program counter is loaded with a new value, i.e., for jumps, subroutine
 * calls and returns, taken branches, interrupts, and the reset sequence.
 *
 * Enable to track the control flow, disable to gain speed.
 */
#ifndef PEDDLE_NOTIFY_PC
#define PEDDLE_NOTIFY_PC false
#endif
