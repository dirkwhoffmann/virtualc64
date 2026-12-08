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
#include "RomFile.h"
#include "C64.h"
#include "Roms/RomManager.h"

namespace vc64 {

bool
RomFile::isCompatible(const fs::path &path)
{
    return true;
}

bool
RomFile::isCompatible(const u8 *buf, isize len)
{
    return
    isBasicRomBuffer(buf, len) ||
    isCharRomBuffer(buf, len) ||
    isKernalRomBuffer(buf, len) ||
    isVC1541RomBuffer(buf, len);
}

bool
RomFile::isCompatible(const Buffer<u8> &buf)
{
    return isCompatible(buf.ptr, buf.size);
}

bool
RomFile::isRomBuffer(RomType type, const u8 *buf, isize len)
{
    if (buf == nullptr || len <= 0) return false;

    /* The Rom database decides, so the emulator accepts exactly the Roms a
     * folder scan can locate (see RomManager::registerC64Roms)
     */
    auto traits = retro::vault::RomManager::shared().identify({ buf, usize(len) });
    return traits && traits->type == type;
}

std::optional<RomType>
RomFile::romType(const fs::path &path)
{
    try {
        
        switch (RomFile(path).romFileType) {
                
            case FileType::CHAR_ROM:   return RomType::C64_CHAR;
            case FileType::BASIC_ROM:  return RomType::C64_BASIC;
            case FileType::KERNAL_ROM: return RomType::C64_KERNAL;
            case FileType::VC1541_ROM: return RomType::C64_VC1541;
            default: break;
        }
    
    } catch (...) { }
    
    return {};
}

bool
RomFile::isBasicRomBuffer(const u8 *buf, isize len)
{
    return isRomBuffer(RomType::C64_BASIC, buf, len);
}

bool
RomFile::isCharRomBuffer(const u8 *buf, isize len)
{
    return isRomBuffer(RomType::C64_CHAR, buf, len);
}

bool
RomFile::isKernalRomBuffer(const u8 *buf, isize len)
{
    return isRomBuffer(RomType::C64_KERNAL, buf, len);
}

bool
RomFile::isVC1541RomBuffer(const u8 *buf, isize len)
{
    return isRomBuffer(RomType::C64_VC1541, buf, len);
}

bool
RomFile::isRomBuffer(RomType type, const Buffer<u8> &buf)
{
    return isRomBuffer(type, buf.ptr, buf.size);
}

bool
RomFile::isBasicRomBuffer(const Buffer<u8> &buf)
{
    return isRomBuffer(RomType::C64_BASIC, buf.ptr, buf.size);
}

bool
RomFile::isCharRomBuffer(const Buffer<u8> &buf)
{
    return isRomBuffer(RomType::C64_CHAR, buf.ptr, buf.size);
}

bool
RomFile::isKernalRomBuffer(const Buffer<u8> &buf)
{
    return isRomBuffer(RomType::C64_KERNAL, buf.ptr, buf.size);
}

bool
RomFile::isVC1541RomBuffer(const Buffer<u8> &buf)
{
    return isRomBuffer(RomType::C64_VC1541, buf.ptr, buf.size);
}

void
RomFile::finalizeRead()
{
    // Determine the ROM type
    romFileType =
    isBasicRomBuffer(data.ptr, data.size) ? FileType::BASIC_ROM :
    isCharRomBuffer(data.ptr, data.size) ? FileType::CHAR_ROM :
    isKernalRomBuffer(data.ptr, data.size) ? FileType::KERNAL_ROM :
    isVC1541RomBuffer(data.ptr, data.size) ? FileType::VC1541_ROM :
    FileType::UNKNOWN;

    // Count the number of 0xFF bytes at the beginning of the file
    isize pads = 0; for (; data[pads] == 0xFF; pads++);
    
    // Align to a 1KB grid
    pads &= ~0x3FF;
    
    // Remove the padding bytes
    if (pads) {
        logmsg(LOG_INFO, "Removing %ld padding bytes from Rom file\n", pads);
        strip(pads & ~0x3FF);
    }
}

}
