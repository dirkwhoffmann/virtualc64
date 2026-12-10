// -----------------------------------------------------------------------------
// This file is part of Peddle - A MOS 65xx CPU emulator
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Published under the terms of the MIT License
// -----------------------------------------------------------------------------

#pragma once

#include "PeddleTypes.h"
#include <cstddef>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace PEDDLE_NAMESPACE {

/* Serialization
 *
 * Peddle::serialize() passes the complete state of the CPU to an archive. The
 * same function is used for writing and reading, so the archive decides about
 * the direction. An archive is any class that provides
 *
 *     A &operator<<(T &value)
 *
 * for the types bool, u8, u16, u32, u64, i8, i16, i32 and i64. A writing
 * archive stores the value, a reading archive overwrites it, and other
 * archives (e.g., a checksum generator) only inspect it. Peddle converts all
 * other types (enums, arrays, structures) into these types itself.
 *
 * This header provides three ready-made archives:
 *
 *     ByteWriter   Writes the values into a byte buffer (big-endian)
 *     ByteReader   Reads the values back from a byte buffer
 *     Checksummer  Computes a 64-bit FNV-1a checksum of the values
 *
 * Applications that maintain their own serialization framework can pass their
 * own archives instead.
 */

/// @brief Exception thrown when a snapshot cannot be restored
struct SnapshotError : public std::runtime_error {

    using std::runtime_error::runtime_error;
};

/// @brief Requires the type of a serialized value to be one of the supported types
template <class T> constexpr void checkArchiveType()
{
    static_assert(std::is_same_v<T, bool> || (std::is_integral_v<T> && sizeof(T) <= 8),
                  "Archives only support bool and integers of up to 64 bits");
}

/// @brief Converts a serialized value to an unsigned 64-bit value (without sign extension)
template <class T> constexpr u64 archiveBits(T value)
{
    if constexpr (std::is_same_v<T, bool>) {
        return value ? 1 : 0;
    } else {
        return u64(std::make_unsigned_t<T>(value));
    }
}

/// @brief Writes values into a byte buffer
class ByteWriter {

    std::vector<u8> buffer;

public:

    template <class T> ByteWriter &operator<<(T &value)
    {
        checkArchiveType<T>();
        auto v = archiveBits(value);
        for (int i = int(sizeof(T)) - 1; i >= 0; i--) buffer.push_back(u8(v >> (8 * i)));
        return *this;
    }

    /// @brief Returns the written bytes
    const std::vector<u8> &data() const { return buffer; }

    /// @brief Returns the number of written bytes
    std::size_t size() const { return buffer.size(); }
};

/// @brief Reads values from a byte buffer
class ByteReader {

    const u8 *buffer;
    std::size_t length;
    std::size_t position = 0;

public:

    ByteReader(const u8 *data, std::size_t size) : buffer(data), length(size) { }
    ByteReader(const std::vector<u8> &data) : ByteReader(data.data(), data.size()) { }

    /// @throws SnapshotError if the buffer contains fewer bytes than requested
    template <class T> ByteReader &operator<<(T &value)
    {
        checkArchiveType<T>();
        if (length - position < sizeof(T)) throw SnapshotError("Unexpected end of snapshot data");

        u64 v = 0;
        for (std::size_t i = 0; i < sizeof(T); i++) v = v << 8 | buffer[position++];
        if constexpr (std::is_same_v<T, bool>) value = v != 0; else value = T(v);
        return *this;
    }

    /// @brief Returns the number of bytes that have been read
    std::size_t consumed() const { return position; }
};

/// @brief Computes a 64-bit FNV-1a checksum of the passed values
class Checksummer {

    u64 value = 0xcbf29ce484222325;

public:

    template <class T> Checksummer &operator<<(T &v)
    {
        checkArchiveType<T>();
        value = (value ^ archiveBits(v)) * 0x100000001b3;
        return *this;
    }

    /// @brief Returns the checksum
    u64 checksum() const { return value; }
};

}
