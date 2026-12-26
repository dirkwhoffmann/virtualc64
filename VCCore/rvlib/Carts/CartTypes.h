// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "utl/abilities/Reflectable.h"
#include "rvbase.h"

namespace retro::vault {

//
// Enumerations
//

/* Cartridge types of the Atari 2600. Most of them are named after the address
 * that selects the first or the last bank, which is how the Atari community
 * refers to them. The suffix SC marks cartridges with 128 bytes of extra RAM
 * ("Super Chip").
 *
 * UNKNOWN is the zero value. In the database, it means that the type has to be
 * detected from the image (see CartDetector).
 */
enum class CartType : long
{
    UNKNOWN,

    A26_2K,         // 2 KB, no bank switching
    A26_4K,         // 4 KB, no bank switching
    A26_4KSC,       // 4 KB + RAM
    A26_CV,         // CommaVid (2 KB + 1 KB RAM)
    A26_F8,         // 8 KB Atari
    A26_F8SC,
    A26_F6,         // 16 KB Atari
    A26_F6SC,
    A26_F4,         // 32 KB Atari
    A26_F4SC,
    A26_F0,         // 64 KB Dynacom Megaboy
    A26_EF,         // 64 KB Homestar Runner
    A26_EFSC,
    A26_DF,         // 128 KB CPUWIZ
    A26_DFSC,
    A26_BF,         // 256 KB CPUWIZ
    A26_BFSC,
    A26_E0,         // 8 KB Parker Brothers
    A26_E7,         // 8 - 16 KB M-Network
    A26_FA,         // 12 KB CBS RAM Plus
    A26_FE,         // 8 KB Activision
    A26_3F,         // Tigervision
    A26_3E,         // Tigervision + RAM
    A26_UA,         // 8 KB UA Limited
    A26_0840,       // 8 KB EconoBanking
    A26_AR,         // Supercharger (Arcadia, Starpath)
    A26_DPC,        // Pitfall II
    A26_DPCP,       // Harmony DPC+
    A26_CDF,        // Harmony CDF
    A26_8IN1,       // Multi-game cartridges
    A26_32IN1,

    // Snapshots contain the number of the type, so new types are added here
    A26_0FA0,       // 8 KB, used by Brazilian cartridges
    A26_3EP,        // 3E+ (1 KB banks and RAM in four areas)
    A26_FA2,        // 24 - 28 KB Harmony variant of FA
    A26_2IN1,       // Multi-game cartridges
    A26_4IN1
};

struct CartTypeEnum : utl::Reflectable<CartTypeEnum, CartType> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(CartType::A26_4IN1);

    static const char *_key(CartType value)
    {
        switch (value) {

            case CartType::UNKNOWN:     return "UNKNOWN";
            case CartType::A26_2K:      return "2K";
            case CartType::A26_4K:      return "4K";
            case CartType::A26_4KSC:    return "4KSC";
            case CartType::A26_CV:      return "CV";
            case CartType::A26_F8:      return "F8";
            case CartType::A26_F8SC:    return "F8SC";
            case CartType::A26_F6:      return "F6";
            case CartType::A26_F6SC:    return "F6SC";
            case CartType::A26_F4:      return "F4";
            case CartType::A26_F4SC:    return "F4SC";
            case CartType::A26_F0:      return "F0";
            case CartType::A26_EF:      return "EF";
            case CartType::A26_EFSC:    return "EFSC";
            case CartType::A26_DF:      return "DF";
            case CartType::A26_DFSC:    return "DFSC";
            case CartType::A26_BF:      return "BF";
            case CartType::A26_BFSC:    return "BFSC";
            case CartType::A26_E0:      return "E0";
            case CartType::A26_E7:      return "E7";
            case CartType::A26_FA:      return "FA";
            case CartType::A26_FE:      return "FE";
            case CartType::A26_3F:      return "3F";
            case CartType::A26_3E:      return "3E";
            case CartType::A26_UA:      return "UA";
            case CartType::A26_0840:    return "0840";
            case CartType::A26_AR:      return "AR";
            case CartType::A26_DPC:     return "DPC";
            case CartType::A26_DPCP:    return "DPCP";
            case CartType::A26_CDF:     return "CDF";
            case CartType::A26_8IN1:    return "8IN1";
            case CartType::A26_32IN1:   return "32IN1";
            case CartType::A26_0FA0:    return "0FA0";
            case CartType::A26_3EP:     return "3EP";
            case CartType::A26_FA2:     return "FA2";
            case CartType::A26_2IN1:    return "2IN1";
            case CartType::A26_4IN1:    return "4IN1";
        }
        return "???";
    }

    static const char *help(CartType value)
    {
        switch (value) {

            case CartType::UNKNOWN:     return "Unknown cartridge";
            case CartType::A26_2K:      return "2 KB";
            case CartType::A26_4K:      return "4 KB";
            case CartType::A26_4KSC:    return "4 KB, Super Chip";
            case CartType::A26_CV:      return "CommaVid";
            case CartType::A26_F8:      return "8 KB Atari";
            case CartType::A26_F8SC:    return "8 KB Atari, Super Chip";
            case CartType::A26_F6:      return "16 KB Atari";
            case CartType::A26_F6SC:    return "16 KB Atari, Super Chip";
            case CartType::A26_F4:      return "32 KB Atari";
            case CartType::A26_F4SC:    return "32 KB Atari, Super Chip";
            case CartType::A26_F0:      return "64 KB Megaboy";
            case CartType::A26_EF:      return "64 KB Homestar Runner";
            case CartType::A26_EFSC:    return "64 KB Homestar Runner, Super Chip";
            case CartType::A26_DF:      return "128 KB CPUWIZ";
            case CartType::A26_DFSC:    return "128 KB CPUWIZ, Super Chip";
            case CartType::A26_BF:      return "256 KB CPUWIZ";
            case CartType::A26_BFSC:    return "256 KB CPUWIZ, Super Chip";
            case CartType::A26_E0:      return "8 KB Parker Brothers";
            case CartType::A26_E7:      return "M-Network";
            case CartType::A26_FA:      return "CBS RAM Plus";
            case CartType::A26_FE:      return "8 KB Activision";
            case CartType::A26_3F:      return "Tigervision";
            case CartType::A26_3E:      return "Tigervision + RAM";
            case CartType::A26_UA:      return "8 KB UA Limited";
            case CartType::A26_0840:    return "8 KB EconoBanking";
            case CartType::A26_AR:      return "Supercharger";
            case CartType::A26_DPC:     return "DPC (Pitfall II)";
            case CartType::A26_DPCP:    return "Harmony DPC+";
            case CartType::A26_CDF:     return "Harmony CDF";
            case CartType::A26_8IN1:    return "8 in 1";
            case CartType::A26_32IN1:   return "32 in 1";
            case CartType::A26_0FA0:    return "8 KB Brazilian";
            case CartType::A26_3EP:     return "3E+";
            case CartType::A26_FA2:     return "CBS RAM Plus, Harmony";
            case CartType::A26_2IN1:    return "2 in 1";
            case CartType::A26_4IN1:    return "4 in 1";
        }
        return "";
    }
};

// The TV standard a cartridge has been made for
enum class CartVideo : long { UNKNOWN, NTSC, PAL, SECAM };

struct CartVideoEnum : utl::Reflectable<CartVideoEnum, CartVideo> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(CartVideo::SECAM);

    static const char *_key(CartVideo value)
    {
        switch (value) {

            case CartVideo::UNKNOWN:    return "UNKNOWN";
            case CartVideo::NTSC:       return "NTSC";
            case CartVideo::PAL:        return "PAL";
            case CartVideo::SECAM:      return "SECAM";
        }
        return "???";
    }

    static const char *help(CartVideo value) { return ""; }
};

// The controller a cartridge is played with
enum class CartController : long { UNKNOWN, JOYSTICK, PADDLE, KEYPAD, LIGHTGUN };

struct CartControllerEnum : utl::Reflectable<CartControllerEnum, CartController> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(CartController::LIGHTGUN);

    static const char *_key(CartController value)
    {
        switch (value) {

            case CartController::UNKNOWN:   return "UNKNOWN";
            case CartController::JOYSTICK:  return "JOYSTICK";
            case CartController::PADDLE:    return "PADDLE";
            case CartController::KEYPAD:    return "KEYPAD";
            case CartController::LIGHTGUN:  return "LIGHTGUN";
        }
        return "???";
    }

    static const char *help(CartController value)
    {
        switch (value) {

            case CartController::UNKNOWN:   return "Unknown";
            case CartController::JOYSTICK:  return "Joystick";
            case CartController::PADDLE:    return "Paddles";
            case CartController::KEYPAD:    return "Keypad";
            case CartController::LIGHTGUN:  return "Light gun";
        }
        return "";
    }
};


//
// Structures
//

// A database entry
typedef struct {

    const char *sha1;           // 40 lowercase hex digits
    const char *name;           // Full name, including all remarks
    const char *title;          // Title only
    const char *vendor;         // Empty if unknown
    u16 year;                   // 0 if unknown
    CartType type;              // UNKNOWN if it has to be detected
    CartVideo video;
    CartController controller;
}
CartTraits;

// Describes an existing cartridge image
struct CartInfo {

    // SHA-1 checksum of the image (40 lowercase hex digits)
    string sha1;

    // Location of the file. Empty if the cartridge was identified by image
    fs::path path;

    // Size of the image in bytes
    isize size = 0;

    // Indicates whether the cartridge is listed in the database
    bool listed = false;

    /* Properties taken from the database. For cartridges that aren't listed,
     * they are derived from the image and the file name as far as possible.
     */
    string name;
    string title;
    string vendor;
    u16 year = 0;
    CartType type = CartType::UNKNOWN;
    CartVideo video = CartVideo::UNKNOWN;
    CartController controller = CartController::UNKNOWN;
};

}
