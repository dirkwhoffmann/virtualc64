// -----------------------------------------------------------------------------
// This file is part of corelib - The emulator core framework
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#pragma once

#include "CoreObject.h"
#include "Cloneable.h"
#include "utl/wrappers.h"
#include "utl/abilities/Serializable.h"
#include "utl/abilities/Synchronizable.h"
#include "utl/concurrency.h"
#include <functional>
#include <type_traits>
#include <vector>

namespace corelib {

using utl::Streamable;
using utl::SerCounter;
using utl::SerChecker;
using utl::SerResetter;
using utl::SerReader;
using utl::SerWriter;

/* Identifies the class of a component. The framework does not know the classes
 * of the emulators. It accepts the values of any enumeration.
 */
struct ClassId {

    long value = 0;

    constexpr ClassId() = default;

    template <typename E> requires std::is_enum_v<E>
    constexpr ClassId(E value) : value(long(value)) { }
};

struct Description {
    
    const ClassId type;             // Class identifier
    const char *name;               // Short name
    const char *description;        // Textual descripiton
    const char *shell;              // RetroShell access
    std::vector<string> help;       // RetroShell custom help strings
};

typedef std::vector<Description> Descriptions;

class CoreComponent :
public CoreObject, public Streamable, public utl::Synchronizable {

    // The emulator thread (provides the execution state)
    class Thread &thread;

public:

    // Object identifier (to distinguish instances of the same component)
    const isize objid;

    // Subcomponents
    std::vector<CoreComponent *> subComponents;


    //
    // Initializers
    //
    
public:

    CoreComponent(Thread& ref, isize id = 0) : thread(ref), objid(id) { }


    //
    // Operators
    //

public:

    bool operator== (CoreComponent &other);
    bool operator!= (CoreComponent &other) { return !(other == *this); }

    // Serializers (to be implemented by the subclass)
    virtual void operator << (SerCounter &worker) = 0;
    virtual void operator << (SerChecker &worker) = 0;
    virtual void operator << (SerResetter &worker) = 0;
    virtual void operator << (SerReader &worker) = 0;
    virtual void operator << (SerWriter &worker) = 0;


    //
    // Querying properties
    //

public:

    // Returns the description struct of this component
    virtual const Descriptions &getDescriptions() const = 0;

    // Returns certain elements from the description struct
    const char *objectName() const override;
    const char *description() const override;
    const char *shellName() const;
    const std::vector<string> &shellHelp() const;
    
    // State properties (see Thread class for details)
    virtual bool isInitialized() const;
    virtual bool isPoweredOff() const;
    virtual bool isPoweredOn() const;
    virtual bool isPaused() const;
    virtual bool isRunning() const;
    virtual bool isHalted() const;

    // Throws an exception if the emulator is not ready to power on
    virtual void checkReady() const;

    // Computes a checksum
    u64 checksum(bool recursive);

    // Performs sanity checks
    bool isEmulatorThread() const;
    bool isUserThread() const;
 

    //
    // Controlling the state
    //

public:

    void initialize();
    void powerOn();
    void powerOff();
    void run();
    void pause();
    void halt();
    void warpOn();
    void warpOff();
    void trackOn();
    void trackOff();
    void focus();
    void unfocus();

    void powerOnOff(bool value) { value ? powerOn() : powerOff(); }
    void warpOnOff(bool value) { value ? warpOn() : warpOff(); }
    void trackOnOff(bool value) { value ? trackOn() : trackOff(); }


    //
    // Performing state changes
    //

private:

    virtual void _initialize() { }
    virtual void _checkReady() const { }
    virtual void _powerOn() { }
    virtual void _powerOff() { }
    virtual void _run() { }
    virtual void _pause() { }
    virtual void _halt() { }
    virtual void _warpOn() { }
    virtual void _warpOff() { }
    virtual void _trackOn() { }
    virtual void _trackOff() { }
    virtual void _focus() { }
    virtual void _unfocus() { }


    //
    // Serializing
    //

public:

    // Returns the size of the internal state in bytes
    isize size(bool recursive = true);

    // Resets the internal state
    void reset(bool hard);
    virtual void _willReset(bool hard) { }
    virtual void _didReset(bool hard) { }

    // Convenience wrappers
    void hardReset() { reset(true); }
    void softReset() { reset(false); }

    // Loads the internal state from a memory buffer
    isize loadState(const u8 *buf);
    virtual void _didLoad() { }

    // Saves the internal state to a memory buffer
    isize saveState(u8 *buf);
    virtual void _didSave() { }


    //
    // Working with subcomponents
    //

public:

    // Collects references to this components and all subcomponents
    std::vector<CoreComponent *> collectComponents();
    void collectComponents(std::vector<CoreComponent *> &result);

    // Traverses the component tree and applies a function
    void preoderWalk(std::function<void(CoreComponent *)> func);
    void postorderWalk(std::function<void(CoreComponent *)> func);


    //
    // Misc
    //

public:
    
    // Compares two components and reports differences (for debugging)
    void diff(CoreComponent &other);
};

}

// Implements the serialization operators of a component by calling a function
#define SERIALIZERS(fn) \
void operator << (utl::SerChecker &worker) override { fn(worker); } \
void operator << (utl::SerCounter &worker) override { fn(worker); } \
void operator << (utl::SerResetter &worker) override { fn(worker); } \
void operator << (utl::SerReader &worker) override { fn(worker); } \
void operator << (utl::SerWriter &worker) override { fn(worker); }
