// -----------------------------------------------------------------------------
// This file is part of RetroVault
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "Carts/CartDetector.h"
#include "utl/support/Strings.h"
#include <algorithm>

namespace retro::vault {

CartType
CartDetector::typeOf(const fs::path &path)
{
    auto ext = utl::uppercased(path.extension().string());
    if (ext.size() < 3) return CartType::UNKNOWN;

    // Remove the dot
    ext.erase(0, 1);

    for (auto type : CartTypeEnum::elements()) {

        if (type == CartType::UNKNOWN) continue;

        const string key = CartTypeEnum::key(type);
        if (ext == key || (key.ends_with("SC") && ext + "C" == key)) return type;
    }

    return CartType::UNKNOWN;
}

isize
CartDetector::nominalSize() const
{
    constexpr isize tolerance = 64;

    const auto size = isize(image.size());
    const auto rounded = (size + 512) / 1024;

    return std::abs(size - rounded * 1024) <= tolerance ? rounded : 0;
}

isize
CartDetector::countAccesses(u16 first, u16 last) const
{
    isize result = 0;

    for (usize i = 0; i + 2 < image.size(); i++) {

        switch (image[i]) {

            // Instructions with absolute addressing that access memory
            case 0x0C: case 0x0D: case 0x2C: case 0x2D: case 0x4D: case 0x6D:
            case 0x8C: case 0x8D: case 0x8E: case 0xAC: case 0xAD: case 0xAE:
            case 0xCC: case 0xCD: case 0xEC: case 0xED:
            {
                const auto addr = (image[i + 1] | image[i + 2] << 8) & 0x1FFF;
                if (addr >= first && addr <= last) result++;
                break;
            }
            default:
                break;
        }
    }

    return result;
}

isize
CartDetector::countZeroPageStores(u8 addr) const
{
    isize result = 0;

    for (usize i = 0; i + 1 < image.size(); i++) {

        // STY, STA, STX
        if (image[i] >= 0x84 && image[i] <= 0x86 && image[i + 1] == addr) result++;
    }

    return result;
}

isize
CartDetector::countCalls(isize bank, u8 page) const
{
    isize result = 0;

    const auto first = usize(bank) * 0x1000;
    const auto last = std::min(first + 0x1000, image.size());

    for (usize i = first; i + 2 < last; i++) {

        // JSR
        if (image[i] == 0x20 && image[i + 2] >> 4 == page) result++;
    }

    return result;
}

isize
CartDetector::countText(string_view text) const
{
    isize result = 0;

    for (auto it = image.begin(); ; it++, result++) {

        it = std::search(it, image.end(), text.begin(), text.end(), [](u8 a, char b) { return a == u8(b); });
        if (it == image.end()) return result;
    }
}

bool
CartDetector::hasSuperChip() const
{
    for (usize bank = 0; bank + 0x1000 <= image.size(); bank += 0x1000) {

        // The area for writing is followed by the area for reading
        const auto wr = image.subspan(bank, 0x80);
        const auto rd = image.subspan(bank + 0x80, 0x80);

        auto filled = [](std::span<const u8> bytes) {
            return std::all_of(bytes.begin(), bytes.end(), [&](u8 b) { return b == bytes[0]; });
        };

        if (!std::equal(wr.begin(), wr.end(), rd.begin()) && !(filled(wr) && filled(rd))) return false;
    }

    return image.size() >= 0x1000;
}

CartType
CartDetector::detect() const
{
    const auto size = isize(image.size());

    if (size == 0) return CartType::UNKNOWN;

    // Programs for 3E+ cartridges contain the name of the inventor (TJ)
    if (countText("TJ3E")) return CartType::A26_3EP;

    // Small images can do without bank switching
    if (size <= 2048) return CartType::A26_2K;
    if (nominalSize() <= 4 && size <= 4096 + 64) return CartType::A26_4K;

    // Supercharger tapes come as a sequence of loads. Some dumps are cut off
    if ((size + 2) % 8448 <= 2 || size == 6144) return CartType::A26_AR;

    // Pitfall II comes with 2 KB of graphics data and a random number table
    if (size > 10 * 1024 && size <= 10 * 1024 + 256) return CartType::A26_DPC;

    // Cartridges with an ARM processor carry the name of their driver
    if (size > 16 * 1024 && countText("DPC+") > 1) return CartType::A26_DPCP;
    if (size > 16 * 1024 && countText("CDF") > 1) return CartType::A26_CDF;

    /* Tigervision cartridges switch banks by writing to address 3F, the ones
     * with RAM also by writing to address 3E.
     */
    const auto stores3F = countZeroPageStores(0x3F);
    const auto stores3E = countZeroPageStores(0x3E);

    auto superChip = [&](CartType plain, CartType sc) { return hasSuperChip() ? sc : plain; };

    switch (nominalSize()) {

        case 8:
        {
            const auto f8 = countAccesses(0x1FF8, 0x1FF9);
            const auto e0 = countAccesses(0x1FE0, 0x1FF7);

            // Parker Brothers cartridges have separate hotspots for each slice
            const bool slices = countAccesses(0x1FE0, 0x1FE7) && countAccesses(0x1FF0, 0x1FF7) && e0 > 2 * f8;
            if (slices && e0 > 4) return CartType::A26_E0;

            /* Activision cartridges have no hotspots. They switch banks when
             * the program calls a subroutine in the other bank. The banks are
             * located at Dxxx and Fxxx, and both call the one at Dxxx.
             */
            if (!f8 && countCalls(0, 0xD) > 2 && countCalls(1, 0xD) > 2 &&
                countCalls(0, 0xF) + countCalls(1, 0xF) > 2) return CartType::A26_FE;

            // With fewer hits, it's less certain
            if (slices && e0 > 2) return CartType::A26_E0;

            // UA Limited, including a variant that uses a mirrored address
            if (countAccesses(0x0220, 0x0220) && countAccesses(0x0240, 0x0240)) return CartType::A26_UA;
            if (countAccesses(0x02A0, 0x02A0) && countAccesses(0x02C0, 0x02C0)) return CartType::A26_UA;

            if (stores3F > 2 && stores3F > f8) return stores3E > 2 ? CartType::A26_3E : CartType::A26_3F;
            if (f8) return superChip(CartType::A26_F8, CartType::A26_F8SC);
            if (countAccesses(0x0800, 0x0800) && countAccesses(0x0840, 0x0840)) return CartType::A26_0840;
            if (countAccesses(0x0FA0, 0x0FA0) && countAccesses(0x0FC0, 0x0FC0)) return CartType::A26_0FA0;

            // M-Network cartridges of this size only use the upper hotspots
            if (countAccesses(0x1FE7, 0x1FE7) && countAccesses(0x1FE4, 0x1FE6)) return CartType::A26_E7;

            // Some programs compute the address of the hotspot
            return superChip(CartType::A26_F8, CartType::A26_F8SC);
        }
        case 12:
        {
            const auto fa = countAccesses(0x1FF8, 0x1FFA);
            const auto e7 = countAccesses(0x1FE0, 0x1FEB);

            return e7 > 2 && e7 > fa ? CartType::A26_E7 : CartType::A26_FA;
        }

        case 16:
        {
            const auto f6 = countAccesses(0x1FF6, 0x1FF9);
            const auto e7 = countAccesses(0x1FE0, 0x1FEB);

            if (e7 > 2 && e7 > f6) return CartType::A26_E7;
            return superChip(CartType::A26_F6, CartType::A26_F6SC);
        }
        case 24:
        case 28:
        case 29:

            return CartType::A26_FA2;

        case 32:
        {
            const auto f4 = countAccesses(0x1FF4, 0x1FFB);

            // FA2 images can be filled up with zeroes
            const auto tail = image.subspan(29 * 1024);
            if (std::all_of(tail.begin(), tail.end(), [](u8 b) { return b == 0; })) return CartType::A26_FA2;

            if (stores3F > 1 && stores3F > f4) return stores3E > 2 ? CartType::A26_3E : CartType::A26_3F;
            return superChip(CartType::A26_F4, CartType::A26_F4SC);
        }
        case 64:
        {
            const auto ef = countAccesses(0x1FE0, 0x1FEF);
            const auto f0 = countAccesses(0x1FF0, 0x1FF0);

            if (stores3F > 2 && stores3F > ef + f0) return stores3E > 2 ? CartType::A26_3E : CartType::A26_3F;
            // Megaboy has a single hotspot that selects the next bank
            if (f0 > 1) return CartType::A26_F0;
            if (ef) return superChip(CartType::A26_EF, CartType::A26_EFSC);
            break;
        }
        case 128:
        case 256:
        case 512:
        {
            const auto df = nominalSize() == 128 ? countAccesses(0x1FC0, 0x1FDF) : 0;
            const auto bf = nominalSize() == 256 ? countAccesses(0x1F80, 0x1FBF) : 0;

            if (stores3F > 2 && stores3F > df + bf) return stores3E > 2 ? CartType::A26_3E : CartType::A26_3F;
            if (df) return superChip(CartType::A26_DF, CartType::A26_DFSC);
            if (bf) return superChip(CartType::A26_BF, CartType::A26_BFSC);
            break;
        }
        default:
            break;
    }

    return CartType::UNKNOWN;
}

}
