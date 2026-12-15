// -----------------------------------------------------------------------------
// This file is part of utlib - A lightweight utility library
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "utl/abilities/Hashable.h"
#include "utl/hints.h"
#include <array>
#include <bit>
#include <cstring>

namespace utl {

u32 NO_SANITIZE("unsigned-integer-overflow")
Hashable::fnvIt32(u32 prv, u32 val)
{
    return (prv ^ val) * 0x1000193;
}

u64 NO_SANITIZE("unsigned-integer-overflow")
Hashable::fnvIt64(u64 prv, u64 val)
{
    return (prv ^ val) * 0x100000001b3;
}

u64
Hashable::hash(const u8 *addr, isize size, HashAlgorithm algorithm)
{
    switch (algorithm) {

        case HashAlgorithm::FNV32: return fnv32(addr, size);
        case HashAlgorithm::FNV64: return fnv64(addr, size);
        case HashAlgorithm::CRC16: return crc16(addr, size);
        case HashAlgorithm::CRC32: return crc32(addr, size);

        default:
            fatalError;
    }
}

u32
Hashable::fnv32(const u8 *addr, isize size)
{
    if (addr == nullptr || size == 0) return 0;

    u32 hash = fnvInit32();

    for (isize i = 0; i < size; i++) {
        hash = fnvIt32(hash, (u32)addr[i]);
    }

    return hash;
}

u64
Hashable::fnv64(const u8 *addr, isize size)
{
    if (addr == nullptr || size == 0) return 0;

    u64 hash = fnvInit64();

    for (isize i = 0; i < size; i++) {
        hash = fnvIt64(hash, (u64)addr[i]);
    }

    return hash;
}

u16
Hashable::crc16(const u8 *addr, isize size)
{
    if (addr == nullptr || size == 0) return 0;

    u8 x;
    u16 crc = 0xFFFF;

    while (size--){
        x = crc >> 8 ^ *addr++;
        x ^= x>>4;
        crc = (u16)((crc << 8) ^ ((u16)(x << 12)) ^ ((u16)(x <<5)) ^ ((u16)x));
    }
    return crc;
}

u32
Hashable::crc32(const u8 *addr, isize size)
{
    if (addr == nullptr || size == 0) return 0;

    // Compute CRC-32 table
    static const std::array<u32, 256> table = []{
        std::array<u32, 256> t{};
        for (u32 i = 0; i < 256; ++i) {
            u32 r = i;
            for (int j = 0; j < 8; ++j)
                r = (r & 1 ? 0 : 0xEDB88320) ^ (r >> 1);
            t[i] = r ^ 0xFF000000;
        }
        return t;
    }();

    // Compute CRC-32 checksum
    u32 result = 0;
    for(isize i = 0; i < size; i++)
        result = table[(u8)result ^ addr[i]] ^ result >> 8;

    return result;
}

// Processes a single 64-byte block
static void NO_SANITIZE("unsigned-integer-overflow")
sha1Block(std::array<u32, 5> &state, const u8 *p)
{
    std::array<u32, 80> w;

    // Read the block as sixteen big-endian words and expand them to eighty
    for (usize i = 0; i < 16; i++, p += 4) {
        w[i] = u32(p[0]) << 24 | u32(p[1]) << 16 | u32(p[2]) << 8 | u32(p[3]);
    }
    for (usize i = 16; i < 80; i++) {
        w[i] = std::rotl(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }

    auto [a, b, c, d, e] = state;

    for (usize i = 0; i < 80; i++) {

        u32 f, k;

        if (i < 20)      { f = (b & c) | (~b & d);          k = 0x5A827999; }
        else if (i < 40) { f = b ^ c ^ d;                   k = 0x6ED9EBA1; }
        else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
        else             { f = b ^ c ^ d;                   k = 0xCA62C1D6; }

        const u32 next = std::rotl(a, 5) + f + e + k + w[i];

        e = d;
        d = c;
        c = std::rotl(b, 30);
        b = a;
        a = next;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
}

std::array<u8, 20>
Hashable::sha1(const u8 *addr, isize size)
{
    if (addr == nullptr) size = 0;

    std::array<u32, 5> state = { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0 };

    // Process all complete blocks
    isize pos = 0;
    for (; size - pos >= 64; pos += 64) sha1Block(state, addr + pos);

    /* Pad the remaining bytes with a single 1 bit, zeroes, and the message
     * length in bits. This takes a second block if the length doesn't fit.
     */
    std::array<u8, 128> tail {};
    const auto rest = usize(size - pos);
    const usize padded = rest < 56 ? 64 : 128;

    if (rest) std::memcpy(tail.data(), addr + pos, rest);
    tail[rest] = 0x80;
    for (usize i = 0; i < 8; i++) tail[padded - 1 - i] = u8((u64(size) * 8) >> (8 * i));
    for (usize i = 0; i < padded; i += 64) sha1Block(state, tail.data() + i);

    // Write the digest in big-endian order
    std::array<u8, 20> result;
    for (usize i = 0; i < 20; i++) result[i] = u8(state[i / 4] >> (24 - 8 * (i % 4)));

    return result;
}

string
Hashable::sha1str(const u8 *addr, isize size)
{
    static const char *digits = "0123456789abcdef";
    string result;

    for (auto byte : sha1(addr, size)) {

        result += digits[byte >> 4];
        result += digits[byte & 0xF];
    }

    return result;
}

}
