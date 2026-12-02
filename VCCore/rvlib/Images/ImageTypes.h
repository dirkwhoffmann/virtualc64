// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------
/// @file

#pragma once

#include "utl/abilities/Reflectable.h"

namespace retro::vault {

using utl::i8;
using utl::i16;
using utl::i32;
using utl::i64;
using utl::isize;

using utl::u8;
using utl::u16;
using utl::u32;
using utl::u64;
using utl::usize;

//
// Enumerations
//

/// Type of a media image.
enum class ImageType : long
{
    UNKNOWN,
    FLOPPY,
    HARDDISK,
    TAPE,
    CARTRIDGE,
    EXECUTABLE,
    VM
};

struct ImageTypeEnum : utl::Reflectable<ImageTypeEnum, ImageType>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(ImageType::VM);

    static const char *_key(ImageType value)
    {
        switch (value) {

            case ImageType::UNKNOWN:    return "UNKNOWN";
            case ImageType::FLOPPY:     return "FLOPPY";
            case ImageType::HARDDISK:   return "HARDDISK";
            case ImageType::TAPE:       return "TAPE";
            case ImageType::CARTRIDGE:  return "CARTRIDGE";
            case ImageType::EXECUTABLE: return "EXECUTABLE";
            case ImageType::VM:         return "VM";
        }
        return "???";
    }
    static const char *help(ImageType value)
    {
        switch (value) {

            case ImageType::UNKNOWN:    return "Unknown";
            case ImageType::FLOPPY:     return "Floppy Disk Image";
            case ImageType::HARDDISK:   return "Hard Drive Image";
            case ImageType::TAPE:       return "Tape Image";
            case ImageType::CARTRIDGE:  return "Cartridge Image";
            case ImageType::EXECUTABLE: return "File Image";
            case ImageType::VM:         return "Virtual Machine";
        }
        return "???";
    }
};

/// Format of a disk image or file.
enum class ImageFormat : long
{
    UNKNOWN,
    ADF,
    ADZ,
    EADF,
    HDF,
    HDZ,
    IMG,
    ST,
    DMS,
    EXE,
    D64,
    CAPSULE
};

struct ImageFormatEnum : utl::Reflectable<ImageFormatEnum, ImageFormat>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(ImageFormat::CAPSULE);

    static const char *_key(ImageFormat value)
    {
        switch (value) {

            case ImageFormat::UNKNOWN: return "UNKNOWN";
            case ImageFormat::ADF:     return "ADF";
            case ImageFormat::ADZ:     return "ADZ";
            case ImageFormat::EADF:    return "EADF";
            case ImageFormat::HDF:     return "HDF";
            case ImageFormat::HDZ:     return "HDZ";
            case ImageFormat::IMG:     return "IMG";
            case ImageFormat::ST:      return "ST";
            case ImageFormat::DMS:     return "DMS";
            case ImageFormat::EXE:     return "EXE";
            case ImageFormat::D64:     return "D64";
            case ImageFormat::CAPSULE:     return "CAPSULE";
        }
        return "???";
    }
    static const char *help(ImageFormat value)
    {
        switch (value) {

            case ImageFormat::UNKNOWN: return "Unknown";
            case ImageFormat::ADF:     return "Amiga Disk File";
            case ImageFormat::ADZ:     return "Compressed Amiga Disk File";
            case ImageFormat::EADF:    return "Extended Amiga Disk File";
            case ImageFormat::HDF:     return "Hard Disk File";
            case ImageFormat::HDZ:     return "Compressed Hard Disk File";
            case ImageFormat::IMG:     return "PC Disk Image";
            case ImageFormat::ST:      return "AtariST Disk Image";
            case ImageFormat::DMS:     return "Disk Masher System";
            case ImageFormat::EXE:     return "Amiga Executable";
            case ImageFormat::D64:     return "C64 Floppy Disk";
            case ImageFormat::CAPSULE:     return "Retro Capsule";
        }
        return "???";
    }
};

/// Family of a file system.
enum class FSFamily : long
{
    UNKNOWN,
    AMIGA,
    CBM,
    DOS
};

struct FSFamilyEnum : utl::Reflectable<FSFamilyEnum, FSFamily>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(FSFamily::DOS);

    static const char *_key(FSFamily value)
    {
        switch (value) {

            case FSFamily::UNKNOWN:    return "UNKNOWN";
            case FSFamily::AMIGA:      return "AMIGA";
            case FSFamily::CBM:        return "CBM";
            case FSFamily::DOS:        return "DOS";
        }
        return "???";
    }
    static const char *help(FSFamily value)
    {
        switch (value) {

            case FSFamily::UNKNOWN:    return "Unknown";
            case FSFamily::AMIGA:      return "Amiga File System";
            case FSFamily::CBM:        return "CBM File System";
            case FSFamily::DOS:        return "DOS File System";
        }
        return "???";
    }
};

//
// Structures
//

/// Describes the contents of a disk image.
struct ImageInfo {

    ImageType   type;                   ///< The image type
    ImageFormat format;                 ///< The image format
};

}
