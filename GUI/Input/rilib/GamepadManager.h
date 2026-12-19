// -----------------------------------------------------------------------------
// This file is part of rilib (Retro Input Library)
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>

// SDL's game pad handle (opaque)
struct SDL_Gamepad;

/* The game pad backend of the retro emulators
 *
 * The manager wraps SDL3's game pad API. It keeps track of the connected
 * devices, maintains SDL's mapping database, and forwards button and axis
 * events to a delegate. The library does not depend on any GUI framework and
 * keeps SDL's headers out of its interface, so it can be embedded into Qt apps as well
 * as into native macOS apps.
 *
 * All functions must be called from the same thread (the thread that polls).
 */

namespace retro::input {

// A connected game pad as SDL reports it
struct GamepadInfo {

    // SDL's instance ID (valid as long as the device is connected)
    int id = -1;

    // Device properties
    std::string name;
    std::string guid;
    int vendorId = -1;
    int productId = -1;
    int productVersion = -1;

    // Controller family as SDL names it ("xbox360", "ps5", ...)
    std::string type;

    // "wired", "wireless", or empty if unknown
    std::string connection;

    // Indicates if SDL knew the device (false: a generic mapping was used)
    bool known = true;

    // The mapping that is currently in effect ("<guid>,<name>,<logic>")
    std::string mapping;

    /* The mapping SDL supplied when this device was connected, before any
     * user override was applied. Kept so a customized device can be put back
     * the way it came, and so a UI can tell the two apart.
     */
    std::string defaultMapping;

    // Returns the logic part of the mapping (without GUID and name)
    std::string mappingLogic() const;
};

// Receives the events of the game pad manager
class GamepadDelegate {

public:

    virtual ~GamepadDelegate() = default;

    // A device has been connected or disconnected
    virtual void gamepadAdded(const GamepadInfo &pad) { }
    virtual void gamepadRemoved(int id) { }

    // An axis has moved. 'normalized' is the value in [-1;1] (dead zone applied).
    virtual void gamepadAxis(int id, uint64_t timestamp, int axis, int value, float normalized) { }

    // A button has been pressed or released
    virtual void gamepadButton(int id, uint64_t timestamp, int button, bool down) { }
};

class GamepadManager {

public:

    enum class LogLevel { Debug, Info, Warning };

    using Logger = std::function<void(LogLevel, const std::string &)>;
    using MappingProvider = std::function<std::string(const std::string &guid)>;

private:

    // A connected device together with SDL's handle
    struct Device {

        GamepadInfo info;
        SDL_Gamepad *handle = nullptr;
    };

    // Indicates if SDL's game pad subsystem is initialized
    bool running = false;

    // The connected devices (indexed by SDL's instance ID)
    std::map<int, Device> devices;

    // Event receiver
    GamepadDelegate *delegate = nullptr;

    // Destination of the log messages (optional)
    Logger logger;

    // Supplies the user's mapping for a device (empty string = no override)
    MappingProvider mappingProvider;

public:

    GamepadManager();
    ~GamepadManager();

    GamepadManager(const GamepadManager &) = delete;
    GamepadManager &operator=(const GamepadManager &) = delete;

    void setDelegate(GamepadDelegate *ptr) { delegate = ptr; }
    void setLogger(Logger func) { logger = std::move(func); }
    void setMappingProvider(MappingProvider func) { mappingProvider = std::move(func); }


    //
    // Starting and stopping
    //

    // Initializes SDL's game pad subsystem. Returns false on failure.
    bool start();

    // Closes all devices and shuts the subsystem down
    void stop();

    bool isRunning() const { return running; }


    //
    // Processing events
    //

    // Processes all pending SDL events
    void poll();


    //
    // Managing mappings
    //

    /* Registers all mappings of a database in the format of SDL's
     * gamecontrollerdb.txt (one mapping per line, '#' starts a comment).
     * Returns the number of mappings SDL has accepted.
     */
    int addMappings(const std::string &database);

    /* Registers a complete SDL mapping string ("<guid>,<name>,<logic>").
     * Returns false if SDL rejected it.
     */
    bool addMapping(const std::string &mapping);

    /* Brings all devices in line with the mapping provider: the user's
     * override if there is one, the device's own mapping otherwise.
     */
    void applyStoredMappings();


    //
    // Querying devices
    //

    // Returns the connected devices
    std::map<int, GamepadInfo> getGamepads() const;

    // Returns a single device (nullptr if it is not connected)
    const GamepadInfo *getGamepad(int id) const;

    // Normalizes an axis value to [-1;1] and applies the dead zone
    static float normalizeAxis(int16_t value);

private:

    void log(LogLevel level, const std::string &msg) const;

    void addGamepad(int id);
    void removeGamepad(int id);

    // Applies the user's override (or the default mapping) to a device
    void applyStoredMapping(Device &device);

    // Re-opens a device so it picks up a mapping that just changed
    void reopen(Device &device);
};

}
