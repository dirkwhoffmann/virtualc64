// -----------------------------------------------------------------------------
// This file is part of rilib (Retro Input Library)
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "GamepadManager.h"
#include <SDL3/SDL.h>
#include <sstream>

namespace retro::input {

std::string
GamepadInfo::mappingLogic() const
{
    // Format is: GUID, Name, Logic
    auto first = mapping.find(',');
    if (first == std::string::npos) return "";

    auto second = mapping.find(',', first + 1);
    if (second == std::string::npos) return "";

    // Remove GUID and Name
    auto result = mapping.substr(second + 1);

    // Remove a trailing comma (if it exists)
    if (!result.empty() && result.back() == ',') result.pop_back();

    return result;
}

GamepadManager::GamepadManager()
{
}

GamepadManager::~GamepadManager()
{
    stop();
}

void
GamepadManager::log(LogLevel level, const std::string &msg) const
{
    if (logger) logger(level, msg);
}

bool
GamepadManager::start()
{
    if (!running) {

        if (!SDL_Init(SDL_INIT_GAMEPAD)) {

            log(LogLevel::Warning, std::string("SDL init failed: ") + SDL_GetError());
            return false;
        }

        running = true;
    }
    return true;
}

void
GamepadManager::stop()
{
    if (running) {

        for (auto &it : devices) {
            SDL_CloseGamepad(it.second.handle);
        }
        devices.clear();

        SDL_QuitSubSystem(SDL_INIT_GAMEPAD);

        running = false;
    }
}

float
GamepadManager::normalizeAxis(int16_t value)
{
    constexpr float deadzone = 8000.0f;

    if (value > deadzone)
        return (value - deadzone) / (32767.0f - deadzone);
    else if (value < -deadzone)
        return (value + deadzone) / (32768.0f - deadzone);
    else
        return 0.0f;
}

void
GamepadManager::poll()
{
    if (!running) return;

    SDL_Event event;

    // Process all pending events
    while (SDL_PollEvent(&event)) {

        switch (event.type) {

            case SDL_EVENT_GAMEPAD_ADDED:

                addGamepad(event.gdevice.which);
                break;

            case SDL_EVENT_GAMEPAD_REMOVED:

                removeGamepad(event.gdevice.which);
                break;

            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            case SDL_EVENT_GAMEPAD_BUTTON_UP: {

                auto &e = event.gbutton;
                if (delegate) delegate->gamepadButton(e.which, e.timestamp, e.button, e.down);
                break;
            }

            case SDL_EVENT_GAMEPAD_AXIS_MOTION: {

                auto &e = event.gaxis;
                if (delegate) delegate->gamepadAxis(e.which, e.timestamp, e.axis, e.value, normalizeAxis(e.value));
                break;
            }

            default:
                break;
        }
    }
}

int
GamepadManager::addMappings(const std::string &database)
{
    std::istringstream in(database);
    std::string line;
    int count = 0;

    while (std::getline(in, line)) {

        // Trim leading and trailing white space
        auto first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) continue;
        auto last = line.find_last_not_of(" \t\r\n");
        line = line.substr(first, last - first + 1);

        // Skip comments
        if (line[0] == '#') continue;

        if (SDL_AddGamepadMapping(line.c_str()) >= 0) count++;
    }

    return count;
}

bool
GamepadManager::addMapping(const std::string &mapping)
{
    if (SDL_AddGamepadMapping(mapping.c_str()) < 0) {

        log(LogLevel::Warning, std::string("Failed to add mapping: ") + SDL_GetError());
        return false;
    }

    log(LogLevel::Debug, "Registered gamepad mapping: " + mapping);
    return true;
}

void
GamepadManager::applyStoredMappings()
{
    for (auto &it : devices) applyStoredMapping(it.second);
}

std::map<int, GamepadInfo>
GamepadManager::getGamepads() const
{
    std::map<int, GamepadInfo> result;
    for (auto &it : devices) result[it.first] = it.second.info;
    return result;
}

const GamepadInfo *
GamepadManager::getGamepad(int id) const
{
    auto it = devices.find(id);
    return it == devices.end() ? nullptr : &it->second.info;
}

void
GamepadManager::addGamepad(int id)
{
    // Verify that the game pad is not yet registered
    if (devices.contains(id)) {

        log(LogLevel::Warning, "SDL game pad " + std::to_string(id) + " already added.");
        return;
    }

    // Check if the connected joystick is recognized. If not, register a default mapping
    bool known = SDL_IsGamepad(id);
    if (!known) {

        const char *generic = "a:b0,b:b1,dpdown:+a1,dpleft:-a0,dpright:+a0,dpup:-a1,x:b2,y:b3";

        if (SDL_Joystick *js = SDL_GetJoystickFromID(id)) {

            char guid[1024];
            SDL_GUIDToString(SDL_GetJoystickGUID(js), guid, sizeof(guid));
            const char *name = SDL_GetJoystickName(js);
            auto mapping = std::string(guid) + "," + (name ? name : "") + "," + generic;
            SDL_AddGamepadMapping(mapping.c_str());
            log(LogLevel::Warning, "Joystick " + std::string(guid) + " registered with default mapping.");
        }
    }

    // Open the game pad
    SDL_Gamepad *gamepad = SDL_OpenGamepad(id);
    if (!gamepad) {

        log(LogLevel::Warning, "Can't open joystick with id: " + std::to_string(id));
        return;
    }

    // Register the game pad
    Device device;
    auto &info = device.info;
    const char *name = SDL_GetGamepadName(gamepad);

    device.handle       = gamepad;
    info.id             = id;
    info.name           = name ? name : "Unknown Joystick";
    info.vendorId       = SDL_GetGamepadVendor(gamepad);
    info.productId      = SDL_GetGamepadProduct(gamepad);
    info.productVersion = SDL_GetGamepadProductVersion(gamepad);
    info.known          = known;

    const char *type    = SDL_GetGamepadStringForType(SDL_GetGamepadType(gamepad));
    info.type           = type ? type : "";

    switch (SDL_GetGamepadConnectionState(gamepad)) {

        case SDL_JOYSTICK_CONNECTION_WIRED:     info.connection = "wired"; break;
        case SDL_JOYSTICK_CONNECTION_WIRELESS:  info.connection = "wireless"; break;
        default:                                info.connection = ""; break;
    }

    // Get the GUID string (32 characters + null terminator)
    SDL_GUID guid = SDL_GetGamepadGUIDForID(id);
    char guidBuf[33];
    SDL_GUIDToString(guid, guidBuf, sizeof(guidBuf));
    info.guid = guidBuf;

    // Get the mapping string
    char *mapping       = SDL_GetGamepadMappingForGUID(guid);
    info.mapping        = mapping ? mapping : "";
    info.defaultMapping = info.mapping;
    SDL_free(mapping);

    auto &stored = devices[id] = device;

    // Adopt the user's override for this device, if there is one
    applyStoredMapping(stored);
    log(LogLevel::Info, "Added GamePad with ID: " + std::to_string(id));

    if (delegate) delegate->gamepadAdded(stored.info);
}

void
GamepadManager::removeGamepad(int id)
{
    // Only proceed if the game pad is registered
    auto it = devices.find(id);
    if (it == devices.end()) return;

    log(LogLevel::Info, "Removing GamePad with ID: " + std::to_string(id));

    // Close the game pad
    if (it->second.handle) {

        SDL_CloseGamepad(it->second.handle);
        log(LogLevel::Debug, "Closed joystick: " + std::to_string(id));
    }

    devices.erase(it);

    if (delegate) delegate->gamepadRemoved(id);
}

void
GamepadManager::applyStoredMapping(Device &device)
{
    auto &info = device.info;

    /* Fall back to the mapping the device came with when there is no
     * override. Doing this unconditionally rather than only when an override
     * exists is what makes "use default" work: SDL has no way to withdraw a
     * mapping, so a customization is undone by putting the original back.
     */
    const std::string stored = mappingProvider ? mappingProvider(info.guid) : "";
    const std::string &wanted = stored.empty() ? info.defaultMapping : stored;

    if (wanted.empty() || wanted == info.mapping) return;

    if (addMapping(wanted)) {

        reopen(device);
        info.mapping = wanted;
    }
}

void
GamepadManager::reopen(Device &device)
{
    if (device.handle) {

        SDL_CloseGamepad(device.handle);
        device.handle = SDL_OpenGamepad(device.info.id);

        if (!device.handle) {
            log(LogLevel::Warning, std::string("Failed to re-open gamepad after mapping update: ") + SDL_GetError());
        }
    }
}

}
