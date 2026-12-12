// -----------------------------------------------------------------------------
// This file is part of Peddle - A MOS 65xx CPU emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

#include "Peddle.h"
#include "PeddleUtils.h"

namespace PEDDLE_NAMESPACE {

// Static lookup tables
MicroInstruction Peddle::actionFunc[256] = { };
const char *Peddle::mnemonic[256] = { };
AddrMode Peddle::addressingMode[256] = { };

Peddle::Peddle()
{
    static isize counter = 0;

    /* Assign a unique ID to this CPU. The ID is not needed for emulation. It
     * is merely provided to allow the client code to easily distinguish
     * between different CPU instances. For instance, VirtualC64 uses it to
     * distinguish the CPUs of the attached floppy drives.
     */
    id = counter++;

    // Initialize the microinstruction lookup table
    registerInstructions();

    // Put the CPU into the power-up state
    clearState();
}

std::string
Peddle::version()
{
    std::string result;

    result = std::to_string(Version::major) + "." + std::to_string(Version::minor);
    if constexpr (Version::patch > 0) result += "." + std::to_string(Version::patch);
    if constexpr (Version::beta > 0) result += 'b' + std::to_string(Version::beta);

    return result;
}

std::string
Peddle::build()
{
#ifdef NDEBUG
    std::string db = "";
#else
    std::string db = " [DEBUG BUILD]";
#endif

    return version() + db + " (" + __DATE__ + " " + __TIME__ + ")";
}

void
Peddle::jump(u16 addr)
{
    reg.pc = reg.pc0 = addr;
    next = fetch;
    if constexpr (PEDDLE_NOTIFY_PC) didChangePC(reg.pc);
}

void
Peddle::setModel(CPUModel cpuModel)
{
    this->cpuModel = cpuModel;
}

bool
Peddle::hasProcessorPort() const
{
    switch (cpuModel) {

        case CPUModel::MOS_6502:  return hasProcessorPort<CPUModel::MOS_6502>();
        case CPUModel::MOS_6507:  return hasProcessorPort<CPUModel::MOS_6507>();
        case CPUModel::MOS_6510:  return hasProcessorPort<CPUModel::MOS_6510>();
        case CPUModel::MOS_8502:  return hasProcessorPort<CPUModel::MOS_8502>();

        default:
            fatalError;
    }

}

template <CPUModel C> bool
Peddle::hasProcessorPort() const
{
    return C == CPUModel::MOS_6510 || C == CPUModel::MOS_8502;
}
template bool Peddle::hasProcessorPort<CPUModel::MOS_6502>() const;
template bool Peddle::hasProcessorPort<CPUModel::MOS_6507>() const;
template bool Peddle::hasProcessorPort<CPUModel::MOS_6510>() const;
template bool Peddle::hasProcessorPort<CPUModel::MOS_8502>() const;

u16
Peddle::getAddrMask() const
{
    switch (cpuModel) {

        case CPUModel::MOS_6502:  return addrMask<CPUModel::MOS_6502>();
        case CPUModel::MOS_6507:  return addrMask<CPUModel::MOS_6507>();
        case CPUModel::MOS_6510:  return addrMask<CPUModel::MOS_6510>();
        case CPUModel::MOS_8502:  return addrMask<CPUModel::MOS_8502>();

        default:
            fatalError;
    }
}

template <CPUModel C> u16
Peddle::addrMask() const
{
    switch (C) {

        case CPUModel::MOS_6507: return 0x1FFF;
        default:                    return 0xFFFF;
    }
}
template u16 Peddle::addrMask<CPUModel::MOS_6502>() const;
template u16 Peddle::addrMask<CPUModel::MOS_6507>() const;
template u16 Peddle::addrMask<CPUModel::MOS_6510>() const;
template u16 Peddle::addrMask<CPUModel::MOS_8502>() const;

void
Peddle::pullDownNmiLine(u8 mask)
{
    assert(mask != 0);

    // Check for falling edge on physical line
    if (!nmiLine) {
        edgeDetector.write(1);
    }

    nmiLine |= mask;
}

void
Peddle::releaseNmiLine(u8 mask)
{
    nmiLine &= ~mask;
}

void
Peddle::pullDownIrqLine(u8 mask)
{
    assert(mask != 0);

    irqLine |= mask;
    levelDetector.write(irqLine);
}

void
Peddle::releaseIrqLine(u8 mask)
{
    irqLine &= ~mask;
    levelDetector.write(irqLine);
}

void
Peddle::pullDownRdyLine(u8 mask)
{
    assert(mask != 0);

    auto old = rdyLine;
    rdyLine |= mask;
    if (!old && rdyLine) rdyLineDown = clock;
}

void
Peddle::releaseRdyLine(u8 mask)
{
    assert(mask != 0);
    
    auto old = rdyLine;
    rdyLine &= ~mask;
    if (old && !rdyLine) rdyLineUp = clock;
}

u8
Peddle::getP() const
{
    u8 result = 0b00100000;

    if (reg.sr.n) result |= N_FLAG;
    if (reg.sr.v) result |= V_FLAG;
    if (reg.sr.b) result |= B_FLAG;
    if (reg.sr.d) result |= D_FLAG;
    if (reg.sr.i) result |= I_FLAG;
    if (reg.sr.z) result |= Z_FLAG;
    if (reg.sr.c) result |= C_FLAG;

    return result;
}

u8
Peddle::getPWithClearedB() const
{
    return getP() & ~B_FLAG;
}

void
Peddle::setP(u8 p)
{
    setPWithoutB(p);
    reg.sr.b = (p & B_FLAG);
}

void
Peddle::setPWithoutB(u8 p)
{
    reg.sr.n = (p & N_FLAG);
    reg.sr.v = (p & V_FLAG);
    reg.sr.d = (p & D_FLAG);
    reg.sr.i = (p & I_FLAG);
    reg.sr.z = (p & Z_FLAG);
    reg.sr.c = (p & C_FLAG);
}

#include "PeddleInit_cpp.h"
#include "PeddleExec_cpp.h"
#include "PeddleMemory_cpp.h"

// Instantiate the public model-specific execution functions for all models
#define PEDDLE_INSTANTIATE(C) \
template void Peddle::executeCycle<C>(); \
template void Peddle::phi2<C>(); \
template i64 Peddle::execute<C>();

PEDDLE_INSTANTIATE(CPUModel::MOS_6502)
PEDDLE_INSTANTIATE(CPUModel::MOS_6507)
PEDDLE_INSTANTIATE(CPUModel::MOS_6510)
PEDDLE_INSTANTIATE(CPUModel::MOS_8502)

#undef PEDDLE_INSTANTIATE

void
Peddle::copyState(const Peddle &other)
{
    // Writing doesn't change the instance, although serialize() is not const
    ByteWriter writer;
    const_cast<Peddle &>(other).serialize(writer);

    ByteReader reader(writer.data());
    serialize(reader);

    cpuModel = other.cpuModel;
}

u64
Peddle::checksum() const
{
    // Inspecting doesn't change the instance, although serialize() is not const
    Checksummer checksummer;
    const_cast<Peddle *>(this)->serialize(checksummer);

    return checksummer.checksum();
}

InstrInfo
Peddle::getInstrInfo(u8 opcode) const
{
    return InstrInfo {

        .mnemonic = mnemonic[opcode],
        .mode = addressingMode[opcode],
        .length = lengthOf(opcode)
    };
}

}
