// -----------------------------------------------------------------------------
// This file is part of utlib - A lightweight utility library
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "utl/common.h"
#include "utl/support/Bits.h"
#include "utl/storage.h"
#include "utl/abilities/Hashable.h"
#include "utl/abilities/Streamable.h"
#include <concepts>
#include <cstring>
#include <type_traits>

namespace utl {

/* Serializers for saving, restoring, resetting, and comparing the state of
 * objects. Objects of classes derived from Streamable can be passed to all of
 * them. They implement operator<< for all serializer types.
 *
 * Emulators use these classes to create snapshots. Changing the output of
 * SerWriter or SerChecker makes all existing snapshots unreadable. The binary
 * format is therefore locked in by a unit test (serializable_tests.cpp).
 */


//
// Basic memory buffer I/O
//

inline u8 read8(const u8 *& buf)
{
    u8 result = R8BE(buf);
    buf += 1;
    return result;
}

inline u16 read16(const u8 *& buf)
{
    u16 result = R16BE(buf);
    buf += 2;
    return result;
}

inline u32 read32(const u8 *& buf)
{
    u32 result = R32BE(buf);
    buf += 4;
    return result;
}

inline u64 read64(const u8 *& buf)
{
    u32 hi = read32(buf);
    u32 lo = read32(buf);
    return ((u64)hi << 32) | lo;
}

inline double readDouble(const u8 *& buf)
{
    double result = 0;
    for (isize i = 0; i < 8; i++) ((u8 *)&result)[i] = read8(buf);
    return result;
}

inline string readString(const u8 *& buf)
{
    u8 len = read8(buf);
    string result = string((const char *)buf, len);
    buf += len;
    return result;
}

inline void write8(u8 *& buf, u8 value)
{
    W8BE(buf, value);
    buf += 1;
}

inline void write16(u8 *& buf, u16 value)
{
    W16BE(buf, value);
    buf += 2;
}

inline void write32(u8 *& buf, u32 value)
{
    W32BE(buf, value);
    buf += 4;
}

inline void write64(u8 *& buf, u64 value)
{
    write32(buf, (u32)(value >> 32));
    write32(buf, (u32)(value));
}

inline void writeDouble(u8 *& buf, double value)
{
    for (isize i = 0; i < 8; i++) write8(buf, ((u8 *)&value)[i]);
}

inline void writeString(u8 *& buf, string value)
{
    auto len = value.length();
    write8(buf, u8(len));
    value.copy((char *)buf, len);
    buf += len;
}


//
// Counter (determines the state size)
//

#define UTL_COUNT(type,size) \
auto& operator<<(type& v) \
{ \
count += size; \
return *this; \
}

#define UTL_COUNT8(type) static_assert(sizeof(type) == 1); UTL_COUNT(type,1)
#define UTL_COUNT16(type) static_assert(sizeof(type) == 2); UTL_COUNT(type,2)
#define UTL_COUNT64(type) static_assert(sizeof(type) <= 8); UTL_COUNT(type,8)
#define UTL_COUNTD(type) static_assert(sizeof(type) <= 8); UTL_COUNT(type,8)

class SerCounter
{
public:

    isize count;

    SerCounter() { count = 0; }

    UTL_COUNT8(const bool)
    UTL_COUNT8(const char)
    UTL_COUNT8(const signed char)
    UTL_COUNT8(const unsigned char)
    UTL_COUNT16(const short)
    UTL_COUNT16(const unsigned short)
    UTL_COUNT64(const int)
    UTL_COUNT64(const unsigned int)
    UTL_COUNT64(const long)
    UTL_COUNT64(const unsigned long)
    UTL_COUNT64(const long long)
    UTL_COUNT64(const unsigned long long)
    UTL_COUNTD(const float)
    UTL_COUNTD(const double)
       
    template <class T>
    auto& operator<<(Buffer<T> &a)
    {
        count += 8 + a.size;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(Array<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        *this << a.elements << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(SortedArray<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        for(isize i = 0; i < N; ++i) *this << a.keys[i];
        *this << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(RingBuffer<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        *this << a.r << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(SortedRingBuffer<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        for(isize i = 0; i < N; ++i) *this << a.keys[i];
        *this << a.r << a.w;
        return *this;
    }

    auto& operator<<(string &v)
    {
        auto len = v.length();
        count += 1 + isize(len);
        return *this;
    }

    template <class T>
    auto& operator<<(std::optional<T> &v)
    {
        if (v) { *this << *v; }
        count += 1;
        return *this;
    }

    template <class T>
    auto& operator<<(std::vector <T> &v)
    {
        auto len = v.size();
        for(usize i = 0; i < len; i++) *this << v[i];
        count += 8;
        return *this;
    }

    template <class T, isize N>
    SerCounter& operator<<(T (&v)[N])
    {
        for(isize i = 0; i < N; ++i) {
            *this << v[i];
        }
        return *this;
    }

    template <class E, class = std::enable_if_t<std::is_enum<E>{}>>
    SerCounter& operator<<(E &v)
    {
        count += sizeof(u64);
        return *this;
    }

    template <std::derived_from<Streamable> T>
    SerCounter& operator<<(T &v)
    {
        v << *this;
        return *this;
    }
};


//
// Checksum generator
//

#define UTL_CHECK(type) \
auto& operator<<(type& v) \
{ \
hash = Hashable::fnvIt64(hash, (u64)v); \
return *this; \
}

class SerChecker
{
public:

    u64 hash;

    SerChecker() { hash = Hashable::fnvInit64(); }

    UTL_CHECK(const bool)
    UTL_CHECK(const char)
    UTL_CHECK(const signed char)
    UTL_CHECK(const unsigned char)
    UTL_CHECK(const short)
    UTL_CHECK(const unsigned short)
    UTL_CHECK(const int)
    UTL_CHECK(const unsigned int)
    UTL_CHECK(const long)
    UTL_CHECK(const unsigned long)
    UTL_CHECK(const long long)
    UTL_CHECK(const unsigned long long)
    UTL_CHECK(const float)
    UTL_CHECK(const double)

    template <class T>
    auto& operator<<(Buffer<T> &a)
    {
        hash = Hashable::fnvIt64(hash, a.fnv64());
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(Array<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        *this << a.elements << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(SortedArray<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        for(isize i = 0; i < N; ++i) *this << a.keys[i];
        *this << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(RingBuffer<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        *this << a.r << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(SortedRingBuffer<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        for(isize i = 0; i < N; ++i) *this << a.keys[i];
        *this << a.r << a.w;
        return *this;
    }

    auto& operator<<(string &v)
    {
        auto len = v.length();
        for (usize i = 0; i < len; i++) {
            hash = Hashable::fnvIt64(hash, v[i]);
        }
        return *this;
    }

    template <class T>
    auto& operator<<(std::optional <T> &v)
    {
        if (v) { *this << *v; }
        return *this;
    }

    template <class T>
    auto& operator<<(std::vector <T> &v)
    {
        isize len = isize(v.size());
        for (isize i = 0; i < len; i++) {
            *this << v[i];
        }
        return *this;
    }

    template <class T, isize N>
    SerChecker& operator<<(T (&v)[N])
    {
        for(isize i = 0; i < N; ++i) {
            *this << v[i];
        }
        return *this;
    }

    template <class E, class = std::enable_if_t<std::is_enum<E>{}>>
    SerChecker& operator<<(E &v)
    {
        hash = Hashable::fnvIt64(hash, u64(v));
        return *this;
    }

    template <std::derived_from<Streamable> T>
    SerChecker& operator<<(T &v)
    {
        v << *this;
        return *this;
    }
};


//
// Reader (Deserializer)
//

#define UTL_DESERIALIZE(type,function) \
SerReader& operator<<(type& v) \
{ \
v = (type)function(ptr); \
return *this; \
}

#define UTL_DESERIALIZE8(type)  static_assert(sizeof(type) == 1); UTL_DESERIALIZE(type,read8)
#define UTL_DESERIALIZE16(type) static_assert(sizeof(type) == 2); UTL_DESERIALIZE(type,read16)
#define UTL_DESERIALIZE64(type) static_assert(sizeof(type) <= 8); UTL_DESERIALIZE(type,read64)
#define UTL_DESERIALIZED(type) static_assert(sizeof(type) <= 8); UTL_DESERIALIZE(type,readDouble)

class SerReader
{
public:

    const u8 *ptr;

    SerReader(const u8 *p) : ptr(p) { }

    UTL_DESERIALIZE8(bool)
    UTL_DESERIALIZE8(char)
    UTL_DESERIALIZE8(signed char)
    UTL_DESERIALIZE8(unsigned char)
    UTL_DESERIALIZE16(short)
    UTL_DESERIALIZE16(unsigned short)
    UTL_DESERIALIZE64(int)
    UTL_DESERIALIZE64(unsigned int)
    UTL_DESERIALIZE64(long)
    UTL_DESERIALIZE64(unsigned long)
    UTL_DESERIALIZE64(long long)
    UTL_DESERIALIZE64(unsigned long long)
    UTL_DESERIALIZED(float)
    UTL_DESERIALIZED(double)

    template <class T>
    auto& operator<<(Buffer<T> &a)
    {
        i64 len;
        *this << len;
        a.init(ptr, isize(len));
        ptr += len;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(Array<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        *this << a.elements << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(SortedArray<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        for(isize i = 0; i < N; ++i) *this << a.keys[i];
        *this << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(RingBuffer<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        *this << a.r << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(SortedRingBuffer<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        for(isize i = 0; i < N; ++i) *this << a.keys[i];
        *this << a.r << a.w;
        return *this;
    }

    auto& operator<<(string &v)
    {
        v = readString(ptr);
        return *this;
    }

    template <class T>
    auto& operator<<(std::optional <T> &v)
    {
        bool b;
        *this << b;
        if (b) {
            T value;
            *this << value;
            v = value;
        }
        return *this;
    }

    template <class T>
    auto& operator<<(std::vector <T> &v)
    {
        i64 len;
        *this << len;
        v.clear();
        v.reserve(len);
        for (isize i = 0; i < len; i++) {
            v.push_back(T());
            *this << v.back();
        }
        return *this;
    }

    template <class T, isize N>
    SerReader& operator<<(T (&v)[N])
    {
        for(isize i = 0; i < N; ++i) {
            *this << v[i];
        }
        return *this;
    }

    template <class E, class = std::enable_if_t<std::is_enum<E>{}>>
    SerReader& operator<<(E &v)
    {
        v = (E)read64(ptr);
        return *this;
    }

    template <std::derived_from<Streamable> T>
    SerReader& operator<<(T &v)
    {
        v << *this;
        return *this;
    }
    
    void copy(void *dst, isize n)
    {
        std::memcpy(dst, (void *)ptr, n);
        ptr += n;
    }
};


//
// Writer (Serializer)
//

#define UTL_SERIALIZE(type,function,cast) \
SerWriter& operator<<(type& v) \
{ \
function(ptr, (cast)v); \
return *this; \
}

#define UTL_SERIALIZE8(type)  static_assert(sizeof(type) == 1); UTL_SERIALIZE(type,write8,u8)
#define UTL_SERIALIZE16(type) static_assert(sizeof(type) == 2); UTL_SERIALIZE(type,write16,u16)
#define UTL_SERIALIZE64(type) static_assert(sizeof(type) <= 8); UTL_SERIALIZE(type,write64,u64)
#define UTL_SERIALIZED(type) static_assert(sizeof(type) <= 8); UTL_SERIALIZE(type,writeDouble,double)

class SerWriter
{
public:

    u8 *ptr;

    SerWriter(u8 *p) : ptr(p) { }

    UTL_SERIALIZE8(const bool)
    UTL_SERIALIZE8(const char)
    UTL_SERIALIZE8(const signed char)
    UTL_SERIALIZE8(const unsigned char)
    UTL_SERIALIZE16(const short)
    UTL_SERIALIZE16(const unsigned short)
    UTL_SERIALIZE64(const int)
    UTL_SERIALIZE64(const unsigned int)
    UTL_SERIALIZE64(const long)
    UTL_SERIALIZE64(const unsigned long)
    UTL_SERIALIZE64(const long long)
    UTL_SERIALIZE64(const unsigned long long)
    UTL_SERIALIZED(const float)
    UTL_SERIALIZED(const double)

    template <class T>
    auto& operator<<(Buffer<T> &a)
    {
        *this << i64(a.size);
        a.copy(ptr);
        ptr += a.size;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(Array<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        *this << a.elements << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(SortedArray<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        for(isize i = 0; i < N; ++i) *this << a.keys[i];
        *this << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(RingBuffer<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        *this << a.r << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(SortedRingBuffer<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        for(isize i = 0; i < N; ++i) *this << a.keys[i];
        *this << a.r << a.w;
        return *this;
    }

    auto& operator<<(const string &v)
    {
        writeString(ptr, v);
        return *this;
    }

    template <class T>
    auto& operator<<(std::optional <T> &v)
    {
        bool b = v ? true : false;
        *this << b;
        if (b) { *this << *v; }
        return *this;
    }

    template <class T>
    auto& operator<<(std::vector <T> &v)
    {
        auto len = v.size();
        *this << i64(len);
        for (usize i = 0; i < len; i++) {
            *this << v[i];
        }
        return *this;
    }

    template <class T, isize N>
    SerWriter& operator<<(T (&v)[N])
    {
        for(isize i = 0; i < N; ++i) {
            *this << v[i];
        }
        return *this;
    }

    template <class E, class = std::enable_if_t<std::is_enum<E>{}>>
    SerWriter& operator<<(E &v)
    {
        write64(ptr, (long)v);
        return *this;
    }

    template <std::derived_from<Streamable> T>
    SerWriter& operator<<(T &v)
    {
        v << *this;
        return *this;
    }
    
    void copy(const void *src, isize n)
    {
        std::memcpy((void *)ptr, src, n);
        ptr += n;
    }
};


//
// Resetter
//

#define UTL_RESET(type) \
SerResetter& operator<<(type& v) \
{ \
v = (type)0; \
return *this; \
}

class SerResetter
{
    bool hard;

public:

    SerResetter(bool hard) : hard(hard) { };

    bool isHard() { return hard; }
    bool isSoft() { return !isHard(); }

    UTL_RESET(bool)
    UTL_RESET(char)
    UTL_RESET(signed char)
    UTL_RESET(unsigned char)
    UTL_RESET(short)
    UTL_RESET(unsigned short)
    UTL_RESET(int)
    UTL_RESET(unsigned int)
    UTL_RESET(long)
    UTL_RESET(unsigned long)
    UTL_RESET(long long)
    UTL_RESET(unsigned long long)
    UTL_RESET(float)
    UTL_RESET(double)

    template <class T>
    auto& operator<<(Buffer<T> &a)
    {
        a.clear();
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(Array<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        *this << a.elements << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(SortedArray<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        for(isize i = 0; i < N; ++i) *this << a.keys[i];
        *this << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(RingBuffer<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        *this << a.r << a.w;
        return *this;
    }

    template <class T, isize N>
    auto& operator<<(SortedRingBuffer<T, N> &a)
    {
        for(isize i = 0; i < N; ++i) *this << a.elements[i];
        for(isize i = 0; i < N; ++i) *this << a.keys[i];
        *this << a.r << a.w;
        return *this;
    }

    auto& operator<<(string &v)
    {
        v = "";
        return *this;
    }

    template <class T>
    auto& operator<<(std::optional <T> &v)
    {
        v = { };
        return *this;
    }

    template <class T>
    auto& operator<<(std::vector <T> &v)
    {
        v.clear();
        return *this;
    }

    template <class T, isize N>
    SerResetter& operator<<(T (&v)[N])
    {
        for(isize i = 0; i < N; ++i) {
            *this << v[i];
        }
        return *this;
    }

    template <class E, class = std::enable_if_t<std::is_enum<E>{}>>
    SerResetter& operator<<(E &v)
    {
        v = (E)0;
        return *this;
    }
    template <std::derived_from<Streamable> T>
    SerResetter & operator<<(T &v)
    {
        v << *this;
        return *this;
    }
};

template <class T> inline bool isChecker(T &worker) { return false; }
template <> inline bool isChecker(SerChecker &worker) { return true; }
template <class T> inline bool isResetter(T &worker) { return false; }
template <> inline bool isResetter(SerResetter &worker) { return true; }
template <class T> inline bool isSoftResetter(T &worker) { return false; }
template <> inline bool isSoftResetter(SerResetter &worker) { return worker.isSoft(); }
template <class T> inline bool isHardResetter(T &worker) { return false; }
template <> inline bool isHardResetter(SerResetter &worker) { return worker.isHard(); }

}

// The helper macros are only needed in this file
#undef UTL_COUNT8
#undef UTL_COUNT16
#undef UTL_COUNT64
#undef UTL_COUNTD
#undef UTL_COUNT
#undef UTL_CHECK
#undef UTL_DESERIALIZE8
#undef UTL_DESERIALIZE16
#undef UTL_DESERIALIZE64
#undef UTL_DESERIALIZED
#undef UTL_DESERIALIZE
#undef UTL_SERIALIZE8
#undef UTL_SERIALIZE16
#undef UTL_SERIALIZE64
#undef UTL_SERIALIZED
#undef UTL_SERIALIZE
#undef UTL_RESET
